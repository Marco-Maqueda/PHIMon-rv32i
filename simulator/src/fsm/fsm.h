#ifndef FSM_H
#define FSM_H
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "../util/log.h"

/* Green tag for success */
#define LOG_VALID(fmt, ...) printf("\033[0;32m[VALID] " fmt "\033[0m\n", ##__VA_ARGS__)

typedef enum {
    FSM_IDLE,
    FSM_FETCHING,
    FSM_READY,
} FsmState;

typedef struct {
    FsmState state;
    uint16_t nfa_mask;
    int      accepted_flag; // New: signals main.c to exit after execution
} MitMFSM;

static inline int nfa_feed(uint16_t *mask, uint32_t w)
{
    const uint16_t cur = *mask;
    uint16_t       nxt = 0u;
    int        accepted = 0;

    /* Little Endian Transitions */
    if ((cur & (1u << 0))  && w == 0x00050713u) nxt |= (1u << 1);
    if ((cur & (1u << 1))  && w == 0x00052783u) nxt |= (1u << 2);
    if ((cur & (1u << 2))  && w == 0x40b785b3u) nxt |= (1u << 3);
    if ((cur & (1u << 3))  && w == 0x00452783u) nxt |= (1u << 4);
    if ((cur & (1u << 4))  && w == 0x00f585b3u) nxt |= (1u << 5);
    if ((cur & (1u << 5))  && w == 0x00852503u) nxt |= (1u << 6);
    if ((cur & (1u << 6))  && w == 0x00b50863u) nxt |= (1u << 7) | (1u << 10);
    if ((cur & (1u << 7))  && w == 0x40a58533u) nxt |= (1u << 8);
    if ((cur & (1u << 8))  && w == 0x00b72423u) nxt |= (1u << 9);
    if ((cur & (1u << 9))  && w == 0x00008067u) accepted = 1;
    if ((cur & (1u << 10)) && w == 0x00000513u) nxt |= (1u << 11);
    if ((cur & (1u << 11)) && w == 0x00008067u) accepted = 1;

    *mask = nxt;
    return accepted;
}

#define NFA_INITIAL ((uint16_t)1u)

static inline void fsm_init(MitMFSM *fsm)
{
    fsm->state         = FSM_IDLE;
    fsm->nfa_mask      = NFA_INITIAL;
    fsm->accepted_flag = 0;
    LOG_INFO("MitM FSM initialised.");
}

static inline void fsm_tick(MitMFSM *fsm, uint32_t raw_ir, uint32_t *out_ir)
{
    if (fsm->state != FSM_FETCHING) return;

    int accepted = nfa_feed(&fsm->nfa_mask, raw_ir);

    /* Check for recognition */
    if (accepted) {
        fsm->accepted_flag = 1;
    } 
    /* If not accepted and no possible next states, error out */
    else if (fsm->nfa_mask == 0u) {
        LOG_ERROR("FSM: Program not recognizes. Halting execution.");
        exit(EXIT_FAILURE);
    }

    /* ALWAYS hand the IR to the CPU and set READY. 
       The CPU needs to execute the instruction to advance. */
    *out_ir    = raw_ir;
    fsm->state = FSM_READY;
}

#endif