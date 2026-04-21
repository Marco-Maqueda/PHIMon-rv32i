/*
 * cpu.h -- 
 */

#ifndef CPU_H
#define CPU_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "isa.h"
#include "../fsm/fsm.h"
#include "../util/log.h"

#define REG_BANK_SIZE  32
#define RESET_ADDRESS  0x00000000u

typedef struct {
    /* Canonical RV32I CPU */
    uint32_t regs[REG_BANK_SIZE];
    uint32_t pc;

    /* Simulation helpers */
    uint32_t ir;
    uint8_t  opcode, rd, rs1, rs2, funct3, funct7;
    int32_t  imm;
    bool     cfg_fault;
} RV32I_CPU;

void cpu_reset(RV32I_CPU *cpu) {
    memset(cpu->regs, 0, sizeof(cpu->regs));
    cpu->pc = RESET_ADDRESS;
    cpu->cfg_fault = false;
    LOG_INFO("CPU reset. PC=0x%08X", cpu->pc);
}

int cpu_fetch(RV32I_CPU *cpu, FsmState *fsm_state)
{
    (void)cpu;

    if (*fsm_state == FSM_READY) {
        *fsm_state = FSM_IDLE;
        return 1;
    }

    if (*fsm_state == FSM_IDLE) {
        *fsm_state = FSM_FETCHING;
    }

    return 0;
}

void cpu_decode(RV32I_CPU *cpu)
{
    cpu->opcode = extract_opcode(cpu->ir);
    
    switch (cpu->opcode) {

    case OP_R_TYPE:
        cpu->rd = extract_rd(cpu->ir);
        cpu->rs1 = extract_rs1(cpu->ir);
        cpu->rs2 = extract_rs2(cpu->ir);
        cpu->funct3 = extract_funct3(cpu->ir);
        cpu->funct7 = extract_funct7(cpu->ir);
        break;
    
    case OP_I_ARITH:
        cpu->rd = extract_rd(cpu->ir);
        cpu->rs1 = extract_rs1(cpu->ir);
        cpu->funct3 = extract_funct3(cpu->ir);
        cpu->funct7 = extract_funct7(cpu->ir);
        cpu->imm = extract_imm_I(cpu->ir);
        break;
    
    case OP_I_LOAD:
        cpu->rd = extract_rd(cpu->ir);
        cpu->rs1 = extract_rs1(cpu->ir);
        cpu->funct3 = extract_funct3(cpu->ir);
        cpu->imm = extract_imm_I(cpu->ir);
        break;

    case OP_I_JALR:
        cpu->rd = extract_rd(cpu->ir);
        cpu->rs1 = extract_rs1(cpu->ir);
        cpu->funct3 = extract_funct3(cpu->ir);
        cpu->imm = extract_imm_I(cpu->ir);
        break;

    case OP_S_TYPE:
        cpu->rs1 = extract_rs1(cpu->ir);
        cpu->rs2 = extract_rs2(cpu->ir);
        cpu->funct3 = extract_funct3(cpu->ir);
        cpu->imm = extract_imm_S(cpu->ir);
        break;

    case OP_B_TYPE:
        cpu->rs1 = extract_rs1(cpu->ir);
        cpu->rs2 = extract_rs2(cpu->ir);
        cpu->funct3 = extract_funct3(cpu->ir);
        cpu->imm = extract_imm_B(cpu->ir);
        break;

    case OP_J_JAL:
        cpu->rd = extract_rd(cpu->ir);
        cpu->imm = extract_imm_J(cpu->ir);
        break;

    case OP_U_LUI:
    case OP_U_AUIPC:
        cpu->rd = extract_rd(cpu->ir);
        cpu->imm = extract_imm_U(cpu->ir);
        break;

    /* Invalid instruction fetched */
    default:
        LOG_ERROR("DECODE: Unknown opcode 0x%02X at PC=0x%08X", cpu->opcode, cpu->pc);
        exit(EXIT_FAILURE);
    }
}

void cpu_execute(RV32I_CPU *cpu, uint8_t *mem)
{
    switch (cpu->opcode) {

    case OP_R_TYPE:
        if      (ADD)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] + cpu->regs[cpu->rs2];
        else if (SUB)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] - cpu->regs[cpu->rs2];
        else if (XOR)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] ^ cpu->regs[cpu->rs2];
        else if (OR)   cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] | cpu->regs[cpu->rs2];
        else if (AND)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] & cpu->regs[cpu->rs2];
        else if (SLL)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] << (cpu->regs[cpu->rs2] & 0x1F);
        else if (SRL)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] >> (cpu->regs[cpu->rs2] & 0x1F);
        else if (SRA)  cpu->regs[cpu->rd] = (int32_t)cpu->regs[cpu->rs1] >> (cpu->regs[cpu->rs2] & 0x1F);
        else if (SLT)  cpu->regs[cpu->rd] = ((int32_t)cpu->regs[cpu->rs1] < (int32_t)cpu->regs[cpu->rs2]) ? 1 : 0;
        else if (SLTU) cpu->regs[cpu->rd] = (cpu->regs[cpu->rs1] < cpu->regs[cpu->rs2]) ? 1 : 0;
        else goto invalid;
        break;

    case OP_I_ARITH:
        if      (ADDI)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] + cpu->imm;
        else if (SLTI)  cpu->regs[cpu->rd] = ((int32_t)cpu->regs[cpu->rs1] < cpu->imm) ? 1 : 0;
        else if (SLTIU) cpu->regs[cpu->rd] = (cpu->regs[cpu->rs1] < (uint32_t)cpu->imm) ? 1 : 0;
        else if (XORI)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] ^ cpu->imm;
        else if (ORI)   cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] | cpu->imm;
        else if (ANDI)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] & cpu->imm;
        else if (SLLI)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] << (cpu->imm & 0x1F);
        else if (SRLI)  cpu->regs[cpu->rd] = cpu->regs[cpu->rs1] >> (cpu->imm & 0x1F);
        else if (SRAI)  cpu->regs[cpu->rd] = (int32_t)cpu->regs[cpu->rs1] >> (cpu->imm & 0x1F);
        else goto invalid;
        break;

    case OP_I_LOAD: {
        uint32_t addr = (uint32_t)(cpu->regs[cpu->rs1] + cpu->imm);
        if      (LB)  cpu->regs[cpu->rd] = (int32_t)(int8_t)mem[addr];
        else if (LH)  { int16_t  v; memcpy(&v, &mem[addr], 2); cpu->regs[cpu->rd] = (int32_t)v; }
        else if (LW)  { uint32_t v; memcpy(&v, &mem[addr], 4); cpu->regs[cpu->rd] = v; }
        else if (LBU) cpu->regs[cpu->rd] = mem[addr];
        else if (LHU) { uint16_t v; memcpy(&v, &mem[addr], 2); cpu->regs[cpu->rd] = v; }
        else goto invalid;
        break;
    }

    case OP_I_JALR:
        cpu->regs[cpu->rd] = cpu->pc + 4;
        cpu->pc = (cpu->regs[cpu->rs1] + cpu->imm) & ~1U;
        cpu->regs[0] = 0;
        return;

    case OP_S_TYPE: {
        uint32_t addr = (uint32_t)(cpu->regs[cpu->rs1] + cpu->imm);
        if      (SB) { uint8_t  v = (uint8_t) cpu->regs[cpu->rs2]; memcpy(&mem[addr], &v, 1); }
        else if (SH) { uint16_t v = (uint16_t)cpu->regs[cpu->rs2]; memcpy(&mem[addr], &v, 2); }
        else if (SW) {                                             memcpy(&mem[addr], &cpu->regs[cpu->rs2], 4); }
        else goto invalid;
        break;
    }

    case OP_B_TYPE: {
        int32_t  s1 = (int32_t)cpu->regs[cpu->rs1], s2 = (int32_t)cpu->regs[cpu->rs2];
        uint32_t u1 = cpu->regs[cpu->rs1],          u2 = cpu->regs[cpu->rs2];
        int taken = 0;
        if      (BEQ)  taken = (u1 == u2);
        else if (BNE)  taken = (u1 != u2);
        else if (BLT)  taken = (s1 <  s2);
        else if (BGE)  taken = (s1 >= s2);
        else if (BLTU) taken = (u1 <  u2);
        else if (BGEU) taken = (u1 >= u2);
        else goto invalid;
        if (taken) {
            cpu->pc += cpu->imm;
            cpu->regs[0] = 0;
            return;
        }
        break;
    }

    case OP_J_JAL:
        cpu->regs[cpu->rd] = cpu->pc + 4;
        cpu->pc += cpu->imm;
        cpu->regs[0] = 0;
        return;

    case OP_U_LUI:
        cpu->regs[cpu->rd] = (uint32_t)cpu->imm;
        break;

    case OP_U_AUIPC:
        cpu->regs[cpu->rd] = cpu->pc + (uint32_t)cpu->imm;
        break;

    invalid:
    default:
        LOG_ERROR("EXECUTE: Unhandled opcode 0x%02X", cpu->opcode);
        exit(EXIT_FAILURE);
    }

    cpu->regs[0] = 0;
    cpu->pc += 4;
}

#endif