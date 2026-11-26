/*
 * x64_schedule3.cpp - backward (bottom-up) scheduler
 *
 *  Created on: 2026年11月24日
 *      Author: x
 */

#include "frontend.h"
#include "x64_back_end.h"
#include "basic_block.h"

extern vector<McDepend> mcs_predecessor;
extern vector<McDepend> mcs_successor;
extern vector<ScheduleScore> ready;

#define BACKWARD_STRATEGY 0

static int mc_select(Scope *scp, vector<X64mc> &mcO1)
{
#if BACKWARD_STRATEGY
	// deep first
	return ready.size() - 1;
#else
	int idx_emit = -1;
	int max_latency = -1;
	for (int i = 0; i < ready.size(); i++)
	{
		if (ready[i].latency > max_latency)
		{
			max_latency = ready[i].latency;
			idx_emit = i;
		}
	}
	return idx_emit;
#endif
}

void mc_schd_backward(Scope *scp)
{
	BasicBlock *bb = scp->bb;
	vector<X64mc> &mcO1 = bb->mc_O1;
	int mcO1_size = mcO1.size();
	vector<X64mc> &mcs_schedu = bb->mc_schd;

	scp->consume_cnt_in_bb.clear();
	scp->consume_cnt_in_bb.resize(vr_size);

	vector<int> not_ready_succ_cnt(mcs_successor.size());
	for (int i = 0; i < mcs_successor.size(); i++)
		not_ready_succ_cnt[i] = mcs_successor[i].edges.size();

	ready.clear();
	for (int i = 0; i < mcs_successor.size(); i++)
		if (mcs_successor[i].edges.size() == 0)
			ready.push_back({i, mcO1[i].chain_latency});

	vector<int> backward_order;
	backward_order.reserve(mcO1_size);

	while (!ready.empty())
	{
		int sel = mc_select(scp, mcO1);
		assert(sel >= 0);
		int mc_idx = ready[sel].mc_idx;
		ready.erase(ready.begin() + sel);
		backward_order.push_back(mc_idx);

		for (int pred : mcs_predecessor[mc_idx].edges)
		{
			if (--not_ready_succ_cnt[pred] == 0)
				ready.push_back({pred, mcO1[pred].chain_latency});
		}
	}

	if (backward_order.size() != mcO1_size)
		ERR("mc_schdu3: %d != %d", mcO1_size, (int)backward_order.size());

	for (int i = mcO1_size - 1; i >= 0; i--)
		mcs_schedu.push_back(mcO1[backward_order[i]]);

	for (auto &mc : mcs_schedu)
	{
		update_vr_consume_cnt(scp, mc.s1);
		update_vr_consume_cnt(scp, mc.s2);
	}

	for (int i = 0; i < vr_size; i++)
	{
		int use = scp->use_cnt_in_bb[i];
		int consume = scp->consume_cnt_in_bb[i];
		if (use != consume)
			ERR("scp:%s, MISMATCH %s=%%%d %d!=%d", scp->name.c_str(), vr_name(i), i, use, consume);
	}
}
