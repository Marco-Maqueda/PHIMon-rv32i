"""
cfg_gen.py -- Takes a `.o` file as an argument, and returns the custom CFG
in JSON format by merging the outputs `afbj` and `pdj` from using redare2.
The output JSON has the following structure:
{
    "addr":    <hex_number>,         # The address of block.
    "jump":    <hex_number> | null,  # Address to which the jump goes. (null if the state is terminal)
    "fail":    <hex_number> | null,  # Address to which the program goes in case a failed jump. (null if the jump always happens, or terminal state)
    "inputs":  <dec_number>,         # Number of states that can jump to this block. (0 to entry point)
    "outputs": <dec_number>,         # Number of states this block can go to. (0 for terminal states)
    "ninstr":  <dec_number>,         # Number of instructions on this block. (minimum of 1)
    "instr": [                       # All instructions that conform this block.
        {
            "addr":  <hex_number>,   # Address of the instruction.
            "bytes": <hex_number>,   # Instruction hex representation. (little endian)
        }
        ...
    ]
},
    ...
"""

from pathlib import Path
import r2pipe
import json
import sys

def generate_temp_cfg(_out_path: Path, binary_path: str, function: str = "main") -> None:
    """
    Runs radare2 analysis on `binary_path` and writes two temporary JSON files
    to `_out_path`:
      - block_cfg_<stem>_<function>.json : raw basic block metadata (from afbj)
      - instr_cfg_<stem>_<function>.json : raw instruction listing (from pdj)

    Args:
        _out_path:    Directory where output JSON files will be written.
        binary_path:  Path to the binary or .o file to analyse.
        function:     Function name/address to seek to before analysis (default "main").
    """
    try:
        r2 = r2pipe.open(binary_path, flags=["-2"])
        r2.cmd("aaa")
        r2.cmd(f"s {function}")
        blocks_raw = r2.cmdj("afbj")
        instr_raw  = r2.cmdj("pdj")
        r2.quit()
    except Exception as e:
        print(f"radare2 couldn't be used: {e}. Make sure r2pipe is installed.")
        sys.exit(1)

    try:
        _out_path = Path(_out_path)
        stem = Path(binary_path).stem
        block_path = _out_path / f"block_cfg_{stem}_{function}.json"
        instr_path = _out_path / f"instr_cfg_{stem}_{function}.json"
        with open(block_path, "w") as f:
            json.dump(blocks_raw, f, indent=2)
        with open(instr_path, "w") as f:
            json.dump(instr_raw, f, indent=2)
    except Exception as e:
        print(f"Files could not be written: {e}")
        sys.exit(1)

def _hex32(value: int | str | None) -> str | None:
    """Formats a value as a zero-padded 32-bit hex string (e.g. 0x080001fe).
    Accepts plain integers, or hex strings with or without 0x prefix (from r2 bytes fields).
    Returns None as-is for optional fields like jump/fail."""
    if value is None:
        return None
    if isinstance(value, str):
        value = int(value, 16)
    return f"0x{value:08x}"

def format_final_cfg(_out_path: Path, binary_path: str, function: str = "main") -> None:
    """
    Reads the two temporary JSON files produced by generate_temp_cfg and merges
    them into the final CFG format described in the module docstring.

    Block structure (addr, jump, fail, inputs, outputs, ninstr) comes from the
    afbj file. Per-instruction bytes are sourced from the pdj file, matched by
    address, falling back to the bytes already present in afbj ops.

    Writes: cfg_<stem>_<function>.json into _out_path.

    Args:
        _out_path:    Directory where temp files live and output will be written.
        binary_path:  Path to the original binary (used to derive the file stem).
        function:     Function name used during generation (default "main").
    """
    stem = Path(binary_path).stem
    block_path = _out_path / f"block_cfg_{stem}_{function}.json"
    instr_path = _out_path / f"instr_cfg_{stem}_{function}.json"

    try:
        with open(block_path) as f:
            blocks_raw = json.load(f)
        with open(instr_path) as f:
            instr_raw = json.load(f)
    except Exception as e:
        print(f"Could not read temp files: {e}")
        sys.exit(1)

    instr_lookup: dict = {instr["addr"]: instr["bytes"] for instr in instr_raw}

    cfg = []
    for block in blocks_raw:
        instr_list = [
            {
                "addr":  _hex32(addr),
                "bytes": _hex32(instr_lookup.get(addr)),
            }
            for addr in block.get("instrs", [])
        ]
        cfg.append({
            "addr":    _hex32(block["addr"]),
            "jump":    _hex32(block.get("jump")),
            "fail":    _hex32(block.get("fail")),
            "inputs":  block["inputs"],
            "outputs": block["outputs"],
            "ninstr":  block["ninstr"],
            "instr":   instr_list,
        })

    out_path = _out_path / f"cfg_{stem}_{function}.json"
    try:
        with open(out_path, "w") as f:
            json.dump(cfg, f, indent=2)
    except Exception as e:
        print(f"Could not write output file: {e}")
        sys.exit(1)

if __name__ == "__main__":
    import sys
    if len(sys.argv) < 3:
        print("Usage: cfg_gen.py <_out_path> <binary_path> [function]")
        sys.exit(1)

    out_path    = Path(sys.argv[1])
    binary_path = sys.argv[2]
    function    = sys.argv[3] if len(sys.argv) > 3 else "main"

    generate_temp_cfg(out_path, binary_path, function)
    format_final_cfg(out_path, binary_path, function)