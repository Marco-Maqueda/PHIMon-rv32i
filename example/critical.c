/*
 * critical.c
 * Compiled with: 
 * riscv64-unknown-elf-gcc \
 *	-march=rv32i \
 *	-mabi=ilp32 \
 *	-O1 \
 *	-mno-relax \
 *	-c critical.c -o critical.o
 *
*/

/* Minimal stub of struct rq sufficient for calc_load_fold_active. */
struct rq {
    unsigned int  nr_running;
    unsigned long nr_uninterruptible;
    long          calc_load_active;
};

long calc_load_fold_active(struct rq *this_rq, long adjust)
{
	long nr_active, delta = 0;

	nr_active = this_rq->nr_running - adjust;
	nr_active += (long)this_rq->nr_uninterruptible;

	if (nr_active != this_rq->calc_load_active) {
		delta = nr_active - this_rq->calc_load_active;
		this_rq->calc_load_active = nr_active;
	}

	return delta;
}