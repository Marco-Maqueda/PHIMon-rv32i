/*
 * main.c -- RV32I simulator entry point.
 */

#ifdef _WIN32
    #include <windows.h>
#endif

#include <stdio.h>
#include "log.h"
#include "ram.h"
#include "fsm.h"
#include "cpu.h"

#define SIM_MAX_CYCLES  1000000
#define SIM_TRACE_REGS  0        /* Set to 1 to log every register write */

static RV32I_CPU cpu;
static MitMFSM   fsm;
static RAM       ram;

static int cpu_step(uint32_t cycle)
{
    /* 1. CPU evaluates fetch state */
    if (!cpu_fetch(&cpu, &fsm.state)) {
        
        /* 2. If the CPU just requested a fetch, read RAM and tick FSM */
        if (fsm.state == FSM_FETCHING) {
            if (cpu.pc + 3 >= RAM_SIZE) {
                LOG_ERROR("Fetch Error: PC 0x%08X out of RAM bounds.", cpu.pc);
                return 0;
            }
            
            uint32_t raw_ir;
            memcpy(&raw_ir, &ram.data[cpu.pc], sizeof(uint32_t));
            fsm_tick(&fsm, raw_ir, &cpu.ir);
        }
        
        return 0;
    }

    /* 3. Execute normally once fetch is complete */
    cpu_decode(&cpu);
    LOG_INFO("Cycle %-6u | PC=0x%08X | opcode=0x%02X | rd=x%u  rs1=x%u  rs2=x%u | imm=%d",
             cycle, cpu.pc, cpu.opcode, cpu.rd, cpu.rs1, cpu.rs2, cpu.imm);

    cpu_execute(&cpu, ram.data);

    return 1;
}

static void dump_registers(void)
{
    LOG_INFO("──── Register dump ─────────────────────────");
    for (int i = 0; i < REG_BANK_SIZE; i++) {
        if (cpu.regs[i] != 0)
            LOG_INFO("  x%-2d = 0x%08X  (%d)", i, cpu.regs[i], (int32_t)cpu.regs[i]);
    }
    LOG_INFO("  PC  = 0x%08X", cpu.pc);
}

int main(void)
{
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif
    
    LOG_INFO("RV32I Simulator starting.");

    ram_init(&ram);
    fsm_init(&fsm);
    cpu_reset(&cpu);

    LOG_INFO("Simulation limit: %d cycles.", SIM_MAX_CYCLES);

    uint32_t cycles   = 0;
    uint32_t retired  = 0;

    while (cycles < SIM_MAX_CYCLES) {

        uint32_t pc_before = cpu.pc;

        if (cpu_step(cycles)) {
            retired++;
            if (cpu.pc == pc_before) {
                LOG_WARN("Halt detected - PC stuck at 0x%08X.", cpu.pc);
                break;
            }
        }

        cycles++;
    }

    if (cycles == SIM_MAX_CYCLES)
        LOG_WARN("Cycle limit (%d) reached.", SIM_MAX_CYCLES);

    LOG_INFO("Simulation complete. Cycles: %u | Instructions retired: %u", cycles, retired);

    dump_registers();

    return 0;
}