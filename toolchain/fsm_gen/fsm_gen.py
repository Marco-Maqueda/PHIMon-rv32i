"""
fsm_gen.py -- Reads the JSON CFG and creates a the FSM transition matrix
that accepts each step represented on the CFG, rejects any other.
The transition matrix is represented on a `.csv` with the following structure:

state,     input,     next_state
<dec_num>, <hex_num>, {<dec_num>, <dec_num>} | <dec_num> | (empty)

Where:
  - state:      Sequential integer index (0, 1, 2...) of each instruction,
                assigned in block order of appearance.
  - input:      The instruction bytes in 0x-prefixed 32-bit hex (mode 2).
  - next_state: The state(s) that follow this instruction:
                  - Consecutive instruction      → single next index
                  - Unconditional jump (fail=null) → single target index
                  - Conditional branch            → {jump_index,fail_index}
                  - Terminal block (no jump/fail) → empty (implicit terminal)

There are multiple modes to define the input column:
    1. PC sensitive.
    2. Full instruction. (currently implemented)
    3. Only opcode.
"""
from pathlib import Path
import sys
import json
import csv


def generate_fsm_tm(_out_path: Path, _cfg_json_path: Path, _mode: int) -> None:
    """
    Reads the CFG JSON produced by cfg_gen.py and writes a FSM transition
    matrix CSV to _out_path.

    The state column is a sequential integer index (0, 1, 2...) mapped from
    each instruction address in order of appearance across all blocks.
    The input is the instruction bytes (full instruction, mode 2).
    The next_state is derived from instruction position and block jump/fail fields:
      - Non-final instructions point to the immediately following state index.
      - Final instruction of an unconditional block (jump set, fail null) points
        to the jump target's state index.
      - Final instruction of a conditional block (both jump and fail set) produces
        a set containing both target state indices.
      - Final instruction of a terminal block (neither jump nor fail) is left empty.

    Args:
        _out_path:      Directory where the output CSV will be written.
        _cfg_json_path: Path to the cfg_<stem>_<function>.json file to read.
        _mode:          Input encoding mode. Currently only mode 2 is implemented.
    """
    try:
        _cfg_json_path = Path(_cfg_json_path)
        with open(_cfg_json_path) as f:
            cfg_json = json.load(f)
    except Exception as e:
        print(f"Could not read {_cfg_json_path}: {e}")
        sys.exit(1)

    # Build a global addr -> state_index mapping by iterating all instructions
    # in block order, preserving appearance order across blocks.
    all_addrs = []
    for block in cfg_json:
        for instr in block["instr"]:
            all_addrs.append(instr["addr"])

    addr_to_state = {addr: idx for idx, addr in enumerate(all_addrs)}

    tm_csv = []
    for block in cfg_json:
        instrs  = block["instr"]
        jump    = block.get("jump")  # hex string or None
        fail    = block.get("fail")  # hex string or None

        for i, instr in enumerate(instrs):
            state   = addr_to_state[instr["addr"]]
            inp     = instr["bytes"]
            is_last = (i == len(instrs) - 1)

            if not is_last:
                # Consecutive instruction: next state is the following address
                next_state = str(addr_to_state[instrs[i + 1]["addr"]])

            elif jump is not None and fail is None:
                # Unconditional jump: single target
                next_state = str(addr_to_state[jump])

            elif jump is not None and fail is not None:
                # Conditional branch: both targets are valid next states
                next_state = f"{addr_to_state[jump]},{addr_to_state[fail]}"

            else:
                # Terminal block: no outgoing transitions
                next_state = ""

            tm_csv.append({
                "state":      state,
                "input":      inp,
                "next_state": next_state,
            })

    # Build output filename: cfg_file_main.json -> fsm_file_main.csv
    out_name = _cfg_json_path.stem.replace("cfg_", "fsm_", 1) + ".csv"
    out_file = _out_path / out_name
    try:
        with open(out_file, "w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=["state", "input", "next_state"])
            writer.writeheader()
            writer.writerows(tm_csv)
    except Exception as e:
        print(f"Could not write {out_file}: {e}")
        sys.exit(1)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: fsm_gen.py <out_path> <cfg_json_path> [mode]")
        print("  out_path:      Directory to write the output CSV into.")
        print("  cfg_json_path: Path to the cfg_<stem>_<function>.json file.")
        print("  mode:          Input encoding mode (default: 2 = full instruction).")
        sys.exit(1)

    out_path      = Path(sys.argv[1])
    cfg_json_path = Path(sys.argv[2])
    mode          = int(sys.argv[3]) if len(sys.argv) > 3 else 2

    generate_fsm_tm(out_path, cfg_json_path, mode)