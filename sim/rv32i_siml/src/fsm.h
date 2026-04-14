#ifndef FSM_H
#define FSM_H

#include <stdint.h>
#include "log.h"

typedef enum {
    FSM_IDLE,
    FSM_FETCHING,
    FSM_READY,
} FsmState;

typedef struct {
    FsmState state;
} MitMFSM;

static inline void fsm_init(MitMFSM *fsm)
{
    fsm->state = FSM_IDLE;
    LOG_INFO("MitM FSM initialised.");
}

static inline void fsm_tick(MitMFSM *fsm, uint32_t raw_ir, uint32_t *out_ir)
{
    switch (fsm->state) {
    case FSM_IDLE:
        break;

    case FSM_FETCHING:

        /* FSM Core Logic Here */    

        *out_ir = raw_ir;
        
        fsm->state = FSM_READY;
        LOG_TRACE("FSM: Processed IR=0x%08X", *out_ir);
        break;

    case FSM_READY:
        /* Waiting for the CPU to acknowledge and clear the state */
        break;
    }
}

#endif