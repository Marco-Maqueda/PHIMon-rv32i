"""
CFG to FSM Metadata Compiler
----------------------------
This module translates a Control Flow Graph (CFG) into a structured 
Finite State Machine (FSM) representation suitable for both 
software (C) and hardware (VHDL) generation.

Author: Gemini 3 Flash (Adaptive AI)
Year: 2026
"""

import math
import json
import os

# Global Configuration for logic levels
SIGNAL_VALID = 1
SIGNAL_INVALID = 0

class FSMCompiler:
    def __init__(self, triplets, alphabet, start_node, end_node):
        """
        Initializes the compiler with CFG parameters.
        
        Args:
            triplets (list): List of (current_state, input, next_state)
            alphabet (set): Set of all possible instruction strings
            start_node (str): The entry point of the program
            end_node (str): The termination node
        """
        self.triplets = triplets
        self.alphabet = sorted(list(alphabet))
        self.start_node = start_node
        self.end_node = end_node
        
        # Add Error/Trap state for robust syntax checking
        self.nodes = sorted(list(set([t[0] for t in triplets] + [t[2] for t in triplets] + [start_node, end_node])))
        self.trap_state = "STATE_SYNTAX_ERR"
        if self.trap_state not in self.nodes:
            self.nodes.append(self.trap_state)

    def _calculate_bit_widths(self):
        """Calculates minimum bits required for states and alphabet."""
        state_bits = math.ceil(math.log2(len(self.nodes)))
        input_bits = math.ceil(math.log2(len(self.alphabet)))
        return max(1, state_bits), max(1, input_bits)

    def compile(self, filename="fsm_out.json"):
        """
        Generates the FSM truth table and saves it as JSON metadata.
        """
        s_bits, i_bits = self._calculate_bit_widths()
        
        # Mapping names to integers/binary values
        state_map = {node: i for i, node in enumerate(self.nodes)}
        input_map = {instr: i for i, instr in enumerate(self.alphabet)}
        
        transition_dict = {(t[0], t[1]): t[2] for t in self.triplets}
        
        truth_table = []
        
        # Exhaustive search of the bit-space to capture all "Don't Cares"
        for s_val in range(2**s_bits):
            for i_val in range(2**i_bits):
                # Reverse lookup
                s_name = next((k for k, v in state_map.items() if v == s_val), None)
                i_name = next((k for k, v in input_map.items() if v == i_val), None)
                
                res = {
                    "in_state": s_val,
                    "in_char": i_val,
                    "out_state": state_map[self.trap_state],
                    "is_valid": SIGNAL_INVALID,
                    "type": "undefined" 
                }

                if s_name is None or i_name is None:
                    res["type"] = "dont_care"
                elif s_name == self.end_node:
                    res["out_state"] = state_map[self.end_node]
                    res["type"] = "terminal"
                elif (s_name, i_name) in transition_dict:
                    res["out_state"] = state_map[transition_dict[(s_name, i_name)]]
                    res["is_valid"] = SIGNAL_VALID
                    res["type"] = "transition"
                
                truth_table.append(res)

        metadata = {
            "specification": {
                "state_bits": s_bits,
                "input_bits": i_bits,
                "start_state": state_map[self.start_node],
                "trap_state": state_map[self.trap_state],
                "total_rows": len(truth_table)
            },
            "mappings": {
                "states": {v: k for k, v in state_map.items()},
                "alphabet": {v: k for k, v in input_map.items()}
            },
            "table": truth_table
        }

        with open(filename, 'w') as f:
            json.dump(metadata, f, indent=4)
        print(f"Compilation successful. Metadata saved to {filename}")

if __name__ == "__main__":
    # Example Program
    cfg = [('A', 'b', 'B'), ('A', 'c', 'C'), ('B', 'a', 'A')]
    alpha = {'a', 'b', 'c'}
    
    compiler = FSMCompiler(cfg, alpha, 'A', 'C')
    compiler.compile()