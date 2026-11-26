/*
 * x64_inst_schdule.cpp
 *
 *  Created on: 2026�?�?3�?
 *      Author: x
 */

#include "frontend.h"
#include "x64_back_end.h"
#include "basic_block.h"
#include <chrono>

extern vector<McDepend> mcs_predecessor;
extern vector<McDepend> mcs_successor;
extern vector<int> not_ready_pred_cnt;
extern vector<ScheduleScore> ready;
extern vector<int> running;
extern int live_pr_cnt;
extern float pressure_score;
extern float last_use_score;

extern int schedu_score_depth;
extern F64 schedu_score_rate;
extern F64 schedu_score_s1s2_rate;

int live_pr_cnt2 = 0;
vector<bool> have_pr;
vector<bool> have_pr2;
vector<int> finished2;
vector<int> consume_cnt2;
vector<int> vr_team;

long g_sel2_calls = 0;
long g_sel2_ready_sum = 0;
long g_sel2_ready_max = 0;
double g_sel2_loop_t = 0;

F64 get_schedu_vr_distance(Scope *scp, int vr)
{
	if (vr < 0)
		return 1;
	vector<X64mc> &mcs_schedu = scp->bb->mc_schd;

	int n = 1;
	F64 ret = 0;
	int c = mcs_schedu.size() - 1;
	for (int i = 0; i < n; i++)
	{
		int idx = c - i;
		if (idx < 0)
			break;

		auto &mc_schedu = mcs_schedu[idx];
		if (vr == mc_schedu.dst || vr == mc_schedu.s1 || vr == mc_schedu.s2)
			return 1;

//		ret /= 4;
	}
	return 0;
}
F64 get_schedu_distance(Scope *scp, int vr)
{
	if (vr < 0)
		return 0;
	vector<X64mc> &mcs_schedu = scp->bb->mc_schd;

	int n = 10;
	F64 a = 2;
	F64 ret = 0;
	int c = mcs_schedu.size() - 1;
	for (int i = 0; i < n; i++)
	{
		int idx = c - i;
		if (idx < 0)
			break;

		auto &mc_schedu = mcs_schedu[idx];
		if (vr == mc_schedu.dst || vr == mc_schedu.s1 || vr == mc_schedu.s2)
		{
//			ret += a;
			return a;
		}

//		a -= 0.0;
	}
	return ret;
}
F64 get_schedu_score(Scope *scp, vector<X64mc> &mcO1, int idx)
{
	static F64 k_list[64];
	static F64 k2_list[64];
	static bool inited = false;
	if (!inited)
	{
		int n = (int) schedu_score_depth;
		F64 k = 1;
		F64 k2 = k / schedu_score_s1s2_rate;
		for (int i = 0; i < n; i++)
		{
			k_list[i] = k;
			k2_list[i] = k2;
			k /= schedu_score_rate;
			k2 /= (schedu_score_rate * 1.0);
		}
		inited = true;
	}

	vector<X64mc> &mcs_schedu = scp->bb->mc_schd;
	auto &mc = mcO1[idx];

	F64 r = 0;
	int n = (int) schedu_score_depth;
	int c = mcs_schedu.size() - 1;
	for (int i = 0; i < n; i++)
	{
		int idx = c - i;
		if (idx < 0)
			break;

		auto &mc_schedu = mcs_schedu[idx];
		if (mc.s1 == mc_schedu.dst)
			r += k_list[i];
		if (mc.s2 == mc_schedu.dst)
			r += k_list[i];
		if (mc.s1 >= 0 && vr_ast(mc.s1)->symb_stamp != SYMB_IMMEDIATE)
		{
			if(mc.s1 == mc_schedu.s1)
			r += k2_list[i];
			if(mc.s1 == mc_schedu.s2)
			r += k2_list[i];
		}
		if (mc.s2 >= 0 && vr_ast(mc.s2)->symb_stamp != SYMB_IMMEDIATE)
		{
			if (mc.s2 == mc_schedu.s1)
			r += k2_list[i];
			if (mc.s2 == mc_schedu.s2)
			r += k2_list[i];
		}
	}
	return r;
}
int mc_select2(Scope *scp, vector<X64mc> &mcO1)
{
//	if(running.size() > 0)
//		return -1;

	g_sel2_calls++;
	g_sel2_ready_sum += ready.size();
	g_sel2_ready_max = std::max<long>(g_sel2_ready_max, ready.size());

	int max_latency = 0;
	int can_emit_cnt = 0;
	for (auto &r : ready)
	{
		r.score = 0;
		r.pr_increase = 0;

		auto &mc = mcO1[r.mc_idx];
		r.can_emit = has_function_unit(mc.stamp);
		if (!r.can_emit)
			continue;

		can_emit_cnt++;
		max_latency = std::max(max_latency, r.latency);
	}
	if (can_emit_cnt == 0)
	{
		assert(running.size() > 0);
		return -1;
	}
	assert(max_latency > 0);
//	LOG("can_emit_cnt=%d", can_emit_cnt);

	if (running.size() > 0 && live_pr_cnt >= X64PR_MAX - 2)
		return -1;

	F64 mx_score = -1e9;
	int idx_emit = -1;
	auto _t_loop = std::chrono::steady_clock::now();

	for (int i = 0; i < ready.size(); i++)
	{
		auto &r = ready[i];
		if (!r.can_emit)
			continue;

		int mc_idx = r.mc_idx;
		const X64mc &mc = mcO1[mc_idx];
		MachineCodeStamp mc_stamp = mc.stamp;

//		F64 rate = (F64) r.latency / (F64)max_latency;
//		r.score += rate * 0.0;
		if (r.latency == max_latency)
			r.score += 2.0;

		F64 m;
		m = get_schedu_score(scp, mcO1, mc_idx);
//		LOG("get_schedu_score: %%%d %f", mcO1[mc_idx].dst, m);
		r.score += m;

		int succ_not_ready_cnt = 0;
		for (int succ : mcs_successor[mc_idx].edges)
		{
			if (not_ready_pred_cnt[succ] > 0)
				succ_not_ready_cnt++;
		}

		float e = mcs_successor[mc_idx].edges.size();
		if ((float) succ_not_ready_cnt / (e + 0.0001) > 0.3)
		{
			r.score -= m;
		}
//		else
//			r.score += bottleneck_score * 0;
//		LOG("other_pred_ready %d %d", a, b);
		F64 pr_score = 1;
		int reamin_s1 = reamin_use_cnt(scp, mc, mc.s1);
		int reamin_s2 = reamin_use_cnt(scp, mc, mc.s2);
		int reamin_dst = reamin_use_cnt(scp, mc, mc.dst);

		if (mc.dst >= 0)	// && mc.dst not have pr
			r.score -= pr_score;
		if (reamin_dst == 1 && succ_not_ready_cnt == 0)
		{
			r.score += pr_score;
		}
		if (reamin_s1 == 1)
		{
			r.score += pr_score + 1;
			r.score += get_schedu_distance(scp, mc.s2);
		}
		if (reamin_s2 == 1)
		{
			r.score += pr_score + 1;
			r.score += get_schedu_distance(scp, mc.s1);
		}
		if (reamin_s1 == 1 && reamin_s2 == 1)
			r.score += 100;

		int pressure_delta = (mc.dst >= 0 ? 1 : 0) -
		    (reamin_s1 == 1) -
		    (reamin_s2 == 1);
		if (pressure_delta > 0 && live_pr_cnt >= X64PR_MAX - 2)
		{
			r.score -= pressure_score;
		}

//		if(get_schedu_vr_distance(scp, mc.s1)
//			&& get_schedu_vr_distance(scp, mc.s2)
//			&&  mcs_successor[mc_idx].edges.size()-succ_not_ready_cnt>0)
//			r.score += 2;

		if (mx_score < ready[i].score)
		{
			mx_score = ready[i].score;
			idx_emit = i;
		}
	}
	g_sel2_loop_t += std::chrono::duration<double>(std::chrono::steady_clock::now() - _t_loop).count();

	if (idx_emit == -1)
	{
		assert(running.size() > 0);
		return -1;
	}

	int mc_idx = ready[idx_emit].mc_idx;
	auto &mc = mcO1[mc_idx];
	bool r = get_function_unit(mc.stamp);
	assert(r);

#if 0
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
	return mc_idx;
}
//void init_select2()
//{
//	have_pr.clear();
//	have_pr.resize(vr_size, 0);
//
//	have_pr2.clear();
//	have_pr2.resize(vr_size, 0);
//
//	finished2.clear();
//	finished2.resize(vr_size, 0);
//
//	vr_team.clear();
//}
