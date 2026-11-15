/*
 * x64_inst_schdule.cpp
 *
 *  Created on: 2026�?�?3�?
 *      Author: x
 */

#include "frontend.h"
#include "x64_back_end.h"
#include "basic_block.h"

extern vector<McDepend> mcs_predecessor;
extern vector<McDepend> mcs_successor;
extern vector<ScheduleScore> ready;
extern vector<int> running;
extern int live_pr_cnt;

extern int schedu_score_depth;
extern F64 schedu_score_rate;

int live_pr_cnt2 = 0;
vector<bool> have_pr;
vector<bool> have_pr2;
vector<int> finished2;
vector<int> consume_cnt2;
vector<int> vr_team;

static int get_pr_increase(Scope *scp, X64mc &mc)
{
	int pr_increase = 0;
	if(mc.dst >= 0)
		pr_increase += !have_pr[mc.dst];
	if(mc.s1 >= 0)
		pr_increase += !have_pr[mc.s1];
	if(mc.s2 >= 0 && vr_ast(mc.s2)->symb_stamp != SYMB_IMMEDIATE)
		pr_increase += !have_pr[mc.s2];

//	if(reamining_use_cnt(scp, mc, mc.s1) == 1)
//		pr_increase -= 1;
//	if(reamining_use_cnt(scp, mc, mc.s2) == 1)
//		pr_increase -= 1;

	return pr_increase;
}
static void increase_pr(Scope *scp, X64mc &mc)
{
	if(mc.dst >= 0 && !have_pr[mc.dst])
	{
		have_pr[mc.dst] = true;
		live_pr_cnt++;
	}
	if(mc.s1 >= 0 && !have_pr[mc.s1])
	{
		have_pr[mc.s1] = true;
		live_pr_cnt++;
	}
	if(mc.s2 >= 0 && vr_ast(mc.s2)->symb_stamp != SYMB_IMMEDIATE && !have_pr[mc.s2])
	{
		have_pr[mc.s2] = true;
		live_pr_cnt++;
	}
}
void release_dead_vr(Scope *scp, X64mc &mc, int mc_idx)
{
	if(mc.dst >= 0 && reamining_use_cnt(scp, mc, mc.dst) == 0 && have_pr[mc.dst])
	{
//		print_mc_err("release_dead_vr", scp, mc, mc_idx);
		have_pr[mc.dst] = false;
		live_pr_cnt--;
	}
	if(mc.s1 >= 0 && reamining_use_cnt(scp, mc, mc.s1) == 0 && have_pr[mc.s1])
	{
		have_pr[mc.s1] = false;
		live_pr_cnt--;
	}
	if(mc.s2 >= 0 && reamining_use_cnt(scp, mc, mc.s2) == 0 && have_pr[mc.s2])
	{
		have_pr[mc.s2] = false;
		live_pr_cnt--;
	}
}
static void victim_vr(X64mc mc, int victim_cnt)
{
	if(victim_cnt <= 0)
		return;

	while (victim_cnt--)
	{
		for (int i = 0; i < vr_size; i++)
		{
			if (!have_pr[i] || i == mc.s1 || i == mc.s2 || i == mc.dst)
				continue;

			have_pr[i] = 0;
			live_pr_cnt--;
		}
	}

}

static bool in_team(int idx)
{
	for(int i : vr_team)
	{
		if(i == idx)
			return true;
	}
	return false;
}
static bool get_pr2(int idx)
{
	if(have_pr2[idx])
		return true;

	if(live_pr_cnt2 < X64PR_MAX)
	{
		have_pr2[idx] = 1;
		live_pr_cnt2++;
		return true;
	}

	for(int i = 0; i < have_pr2.size(); i++)
	{
		if(have_pr2[i] && !in_team(i))
		{
			have_pr2[i] = 0;
			have_pr2[idx] = 1;
			return true;
		}
	}
	return false;
}
static int _get_deep(Scope *scp, vector<X64mc> &mcO1, int idx)
{
	bool stop = 0;
	int mx = 0;
	for (int succ_idx : mcs_successor[idx].edges)
	{
		auto &mc = mcO1[succ_idx];
		if(mc.s1 >= 0)
		{
			if(!finished2[mc.s1] || !have_pr2[mc.s1])
				continue;
		}
		if(mc.s2 >= 0)
		{
			if(!finished2[mc.s2] || !have_pr2[mc.s2])
				continue;
		}
		vr_team.push_back(mc.s1);
		vr_team.push_back(mc.s2);

		if(mc.s1 >= 0 && ++consume_cnt2[mc.s1] == scp->use_cnt_in_bb[mc.s1])
		{
			have_pr2[mc.s1] = 0;
			live_pr_cnt2--;
		}
		if(mc.s2 >= 0 && ++consume_cnt2[mc.s2] == scp->use_cnt_in_bb[mc.s2])
		{
			have_pr2[mc.s2] = 0;
			live_pr_cnt2--;
		}
		if(mc.dst >= 0 && !get_pr2(mc.dst))
		{
			if(mc.s1 >= 0)
				--consume_cnt2[mc.s1];
			if(mc.s2 >= 0)
				--consume_cnt2[mc.s2];

			vr_team.pop_back();
			vr_team.pop_back();
			continue;
		}
		vr_team.push_back(mc.dst);
		finished2[mc.dst] = 1;

		int r = _get_deep(scp, mcO1, succ_idx);
		mx = std::max(mx, r);

		vr_team.pop_back();
		vr_team.pop_back();
		vr_team.pop_back();

		finished2[mc.dst] = 0;

		if(mc.s1 >= 0)
			--consume_cnt2[mc.s1];
		if(mc.s2 >= 0)
			--consume_cnt2[mc.s2];
		if(mc.dst >= 0)
		{
			have_pr2[mc.dst] = 0;
			live_pr_cnt2--;
		}
	}
	return mx;
}
static int get_deep(Scope *scp, vector<X64mc> &mcO1, int idx)
{
	auto &mc = mcO1[idx];

	vr_team.push_back(mc.s1);
	vr_team.push_back(mc.s2);
	vr_team.push_back(mc.dst);


	if (mc.s1 >= 0 && !have_pr[mc.s1])
		get_pr2(mc.s1);
	if (mc.s2 >= 0 && !have_pr[mc.s2])
		get_pr2(mc.s2);
	if (mc.dst >= 0 && !get_pr2(mc.dst))
		get_pr2(mc.dst);

	int d = 0;
	d = _get_deep(scp, mcO1, idx);

	vr_team.pop_back();
	vr_team.pop_back();
	vr_team.pop_back();
	return d;
}

int get_schedu_reference(Scope *scp, int vr)
{
	vector<X64mc> &mcs_schedu = scp->bb->mc_schedu;

	int n = 3;
	int c = mcs_schedu.size() - 1;
	for(int i = 0; i < n; i++)
	{
		int idx = c - i;
		if(idx < 0)
			break;

		auto &mc_schedu = mcs_schedu[idx];
		if (vr == mc_schedu.dst || vr == mc_schedu.s1 || vr == mc_schedu.s2)
			return i;
	}
	return 1000;
}
F64 get_schedu_score(Scope *scp, vector<X64mc> &mcO1, int idx)
{
	vector<X64mc> &mcs_schedu = scp->bb->mc_schedu;
	auto &mc = mcO1[idx];

	F64 r = 0;
	F64 k = 1;
	F64 k2 = k/2;
	k2=0;
	int n = (int)schedu_score_depth;
	int c = mcs_schedu.size() - 1;
	for(int i = 0; i < n; i++)
	{
		int idx = c - i;
		if(idx < 0)
			break;

		auto &mc_schedu = mcs_schedu[idx];
		if(mc.s1 == mc_schedu.dst)
			r += k;
		if(mc.s2 == mc_schedu.dst)
			r += k;

		if(mc.s1 >= 0 && vr_ast(mc.s1)->symb_stamp != SYMB_IMMEDIATE)
		{
			if(mc.s1 == mc_schedu.s1)
				r+=k2;
			if(mc.s1 == mc_schedu.s2)
				r+=k2;
		}

		if (mc.s2 >= 0 && vr_ast(mc.s2)->symb_stamp != SYMB_IMMEDIATE)
		{
			if (mc.s2 == mc_schedu.s1)
				r += k2;
			if (mc.s2 == mc_schedu.s2)
				r += k2;
		}

		k /= schedu_score_rate;
		k2/=schedu_score_rate;
	}
	return r;
}
int mc_select2(Scope *scp, vector<X64mc> &mcO1)
{
	if(running.size() > 0)
		return -1;

	int max_latency = 0;
	int can_emit_cnt = 0;
	for (auto &r : ready)
	{
		r.score = 0;
		r.pr_increase = 0;

		auto &mc = mcO1[r.mc_idx];
		r.can_emit = has_function_unit(mc.stamp);
		if(!r.can_emit)
			continue;

		can_emit_cnt++;
		max_latency = std::max(max_latency, r.latency);

		r.pr_increase = get_pr_increase(scp, mc);
	}
	if (can_emit_cnt == 0)
	{
		assert(running.size() > 0);
		return -1;
	}
	assert(max_latency > 0);
//	LOG("can_emit_cnt=%d", can_emit_cnt);

	int d = -1;

	for (int i = 0; i < ready.size(); i++)
	{
		auto &r = ready[i];
		if(!r.can_emit)
			continue;

		int mc_idx = r.mc_idx;

		const X64mc &mc = mcO1[mc_idx];
		MachineCodeStamp mc_stamp = mc.stamp;

//		r.score += -r.pr_increase;
		F64 pr_score = 1;
		if(mc.dst != -1)	// && mc.dst not have pr
			r.score -= pr_score;
		if(reamining_use_cnt(scp, mc, mc.s1) == 1)
			r.score += pr_score;
		if(reamining_use_cnt(scp, mc, mc.s2) == 1)
			r.score += pr_score;
		if(reamining_use_cnt(scp, mc, mc.s1) == 1 && reamining_use_cnt(scp, mc, mc.s2) == 1)
			r.score += 100;
		if(reamining_use_cnt(scp, mc, mc.s1) == 1 && get_schedu_reference(scp, mc.s2) <= 1)
			r.score += 3;
		if(reamining_use_cnt(scp, mc, mc.s2) == 1 && get_schedu_reference(scp, mc.s1) <= 1)
			r.score += 3;

		F64 rate = ((F64) r.latency / (max_latency + 0.001));
		r.score += rate * 0.2;

		if(r.latency == max_latency)
			r.score += 0.2;

		have_pr2 = have_pr;
		consume_cnt2 = scp->consume_cnt_in_bb;

		F64 m;
//		m = get_deep(scp, mcO1, mc_idx);
//		LOG("get_deep %d", m);
//		r.score += m;

		m = get_schedu_score(scp, mcO1, mc_idx);
		LOG("get_schedu_score: %%%d %f", mcO1[mc_idx].dst, m);
		r.score += m;

		F64 bottleneck_score = 1;
//		bool is_bottleneck = false;
//		int bottleneck_succ = -1;
//		int succ_pending_preds = 0;
		int a =0;
		int b =0;
		for (int succ : mcs_successor[mc_idx].edges)
		{
			for (int pred : mcs_predecessor[succ].edges)
			{
				if(pred == mc_idx)
					continue;
				if(mcO1[pred].status == NOT_READY)
					a++;
//				is_bottleneck = true;
//				bottleneck_succ = succ;
//				succ_pending_preds += mcs_predecessor[succ].edges.size();
			}
		}

		if (a)
		{
			r.score -= m;
//			r.score -= a;
		}
//		else
//			r.score += bottleneck_score * 0;
//		LOG("other_pred_ready %d %d", a, b);

//		for (int succ_idx : mcs_successor[mc_idx].edges)
//		{
//			auto &mc = mcO1[succ_idx];
//			if(mc.s1 >= 0 && have_pr[mc.s1])
//				r.score++;
//			if(mc.s2 >= 0 && have_pr[mc.s2])
//				r.score++;
//			if(mc.dst < 0 || have_pr[mc.dst])
//				r.score++;
//		}
//		if(r.latency == max_latency)
//			r.score += critical_path_score;
//		if(reamining_use_cnt(scp, mc, s1) == 1)
//			r.score += last_use_score;
//		if(reamining_use_cnt(scp, mc, s2) == 1)
//			r.score += last_use_score;
//		if(mc.dst != -1)	// && mc.dst not have pr
//			r.score -= last_use_score;
	}

	F64 mx_score = -1e9;
	int idx_emit = -1;
	for (int i = 0; i < ready.size(); i++)
	{
		if(!ready[i].can_emit)
			continue;

		if (mx_score < ready[i].score)
		{
			mx_score = ready[i].score;
			idx_emit = i;
		}
	}
	if (idx_emit == -1)
	{
		LOG("idx_emit=%d", idx_emit);
		return -1;
	}

	int mc_idx = ready[idx_emit].mc_idx;
	auto &mc = mcO1[mc_idx];
//
//	int over_cnt = ready[idx_emit].pr_increase + live_pr_cnt - pr_limit;
//	if (over_cnt > 0)
//	{
//		if(running.size() > 0)
//			return -1;
//		victim_vr(mc, over_cnt);
//	}

	bool r = get_function_unit(mc.stamp);
	assert(r);
	increase_pr(scp, mc);

#if 1
	static int select_pulled = 0;
	printf("schedu %d: size %lu emit %d "
		"[%s %%%d %%%d %%%d] "
		"score=%.3f running=%lu live_pr_cnt=%d |",
	    select_pulled++, ready.size(), mc_idx,
	    mc.ori_sem.c_str(), mc.dst, mc.s1, mc.s2,
	    ready[idx_emit].score, running.size(), live_pr_cnt);
	for (auto &r : ready)
		printf(" %%%d=%.1f", mcO1[r.mc_idx].dst, r.score);
	printf("\n");
#endif

	ready.erase(ready.begin() + idx_emit);

	vr_team.push_back(mc.s1);
	vr_team.push_back(mc.s2);
	vr_team.push_back(mc.dst);
	return mc_idx;
}
void init_select2()
{
	have_pr.clear();
	have_pr.resize(vr_size, 0);

	have_pr2.clear();
	have_pr2.resize(vr_size, 0);

	finished2.clear();
	finished2.resize(vr_size, 0);

	vr_team.clear();
}
static void _mc_schdu2(Scope *scp, int idx)
{
	BasicBlock *bb = scp->bb;
	vector<X64mc> &mcO1 = bb->mcO1;
	int mcO1_size = mcO1.size();
	vector<X64mc> &mcs_schedu = bb->mc_schedu;

	for(int i : mcs_predecessor[idx].edges)
	{
		auto &mc =mcO1[i];
		if(mc.status == FINISHED)
			continue;
		mc.status = FINISHED;
		mcs_schedu.insert(mcs_schedu.begin(), mc);
		_mc_schdu2(scp, i);
	}
}
static void mc_schdu2(Scope *scp)
{
	BasicBlock *bb = scp->bb;
	vector<X64mc> &mcO1 = bb->mcO1;
	int mcO1_size = mcO1.size();
	vector<X64mc> &mcs_schedu = bb->mc_schedu;

	for(int i = mcO1.size() - 1; i >=0; i--)
	{
		auto &mc =mcO1[i];
		if(mc.status == FINISHED)
			continue;
		if(mcs_successor[i].edges.size() == 0)
		{
			mc.status = FINISHED;
			mcs_schedu.insert(mcs_schedu.begin(), mc);
			_mc_schdu2(scp, i);
		}
	}

}