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

#define USE_SELECT_2 1
#define SCHD_BACKWARD 0

//extern vector<int> prev_write;
//extern vector<vector<int>> prev_read;
extern vector<McDepend> mcs_predecessor;
extern vector<McDepend> mcs_successor;
extern vector<int> not_ready_pred_cnt;

extern vector<int> finished2;

vector<ScheduleScore> ready;
vector<int> running;

//const int pr_limit = X64PR_MAX;
const int alu_unit = 4;
const int imul_unit = 1;
const int div_unit = 1;

int free_reg = X64PR_MAX;
int free_alu_unit = alu_unit;
int free_imul_unit = imul_unit;
int free_div_unit = div_unit;

int live_pr_cnt = 0;

bool has_function_unit(MachineCodeStamp stamp)
{
	switch (stamp)
	{
	case MC_ASSIGN:
		case MC_SAVE_RET:
		case MC_ADD:
		case MC_SUB:
		case MC_CMP_E:
		case MC_CMP_NE:
		case MC_CMP_L:
		case MC_CMP_LE:
		case MC_CMP_G:
		case MC_CMP_GE:
		case MC_TEST:
		return free_alu_unit > 0;

	case MC_IMUL:
		return free_imul_unit > 0;

	case MC_DIV:
		return free_div_unit > 0;

	default:
		ERR("%d \n", stamp);
		break;
	}
	return false;
}
bool get_function_unit(MachineCodeStamp stamp)
{
	switch (stamp)
	{
	case MC_ASSIGN:
		case MC_ADD:
		case MC_SUB:
		case MC_CMP_E:
		case MC_CMP_NE:
		case MC_CMP_L:
		case MC_CMP_LE:
		case MC_CMP_G:
		case MC_CMP_GE:
		case MC_TEST:
		case MC_SAVE_RET:

		if (free_alu_unit > 0)
		{
			free_alu_unit--;
			return true;
		}
		break;

	case MC_IMUL:
		if (free_imul_unit > 0)
		{
			free_imul_unit--;
			return true;
		}
		break;

	case MC_DIV:
		if (free_div_unit > 0)
		{
			free_div_unit--;
			return true;
		}
		break;

	default:
		ERR("%d \n", stamp);
		break;
	}

	return 0;
}
void free_function_unit(MachineCodeStamp stamp)
{
	switch (stamp)
	{
	case MC_ASSIGN:
		case MC_ADD:
		case MC_SUB:
		case MC_CMP_E:
		case MC_CMP_NE:
		case MC_CMP_L:
		case MC_CMP_LE:
		case MC_CMP_G:
		case MC_CMP_GE:
		case MC_TEST:
		case MC_SAVE_RET:

		free_alu_unit++;
		break;

	case MC_IMUL:
		free_imul_unit++;
		break;

	case MC_DIV:
		free_div_unit++;
		break;

	default:
		ERR("%d \n", stamp);
		break;
	}

	assert(free_alu_unit <= alu_unit);
	assert(free_imul_unit <= imul_unit);
	assert(free_div_unit <= div_unit);
}

void print_mc_err(const char *prefix, Scope *scp, const X64mc &mc, int idx)
{
	McDepend &pred = mcs_predecessor[idx];
	printf("v %lu \n", pred.edges.size());
	for (auto i : pred.edges)
		printf("%d ", i);
	printf("\n");

	int dst = mc.dst;
	int s1 = mc.s1;
	int s2 = mc.s2;
	MachineCodeStamp stamp = mc.stamp;

	ERR("%s, scp %s, %d, %s %s(%%%d) %s(%%%d) %s(%%%d)",
	    prefix ? prefix : "",
	    scp ? scp->name.c_str() : "unknown scp", idx,
	    mc_info[stamp].code,
	    dst >= 0 ? vr_tk_src(dst) : "", dst,
	    s1 >= 0 ? vr_tk_src(s1) : "", s1,
	    s2 >= 0 ? vr_tk_src(s2) : "", s2);
}
int reamin_use_cnt(Scope *scp, const X64mc &mc, int vr)
{
	if (vr < 0 || scp->use_cnt_in_bb[vr] == 0)
		return -1;

	Ast *ast = vr_ast(vr);
	if (vr == mc.s2 && (ast->symb_stamp & SYMB_IMMEDIATE))
		return -1;

	return scp->use_cnt_in_bb[vr] - scp->consume_cnt_in_bb[vr];
}

static float init_score = -100;
float last_use_score = init_score;
static float critical_path_score = init_score;
static float critical_path_score_rate = init_score;
static float bottleneck_score = init_score;
float pressure_score = init_score;
static float prede_is_running_score = init_score;
int schedu_score_depth;
F64 schedu_score_rate = init_score;
F64 schedu_score_s1s2_rate = init_score;

static void read_config()
{
	FILE *fp = fopen("score_config.txt", "r");
	if (!fp)
		ERR("missing score_config.txt");

	char line[256];
	while (fgets(line, sizeof(line), fp))
	{
		char key[64];
		float val;
		if (sscanf(line, " %63[^=]=%f", key, &val) == 2)
		{
			if (strcmp(key, "last_use_score") == 0)
				last_use_score = val;
			else if (strcmp(key, "critical_path_score") == 0)
				critical_path_score = val;
			else if (strcmp(key, "critical_path_score_rate") == 0)
				critical_path_score_rate = val;
			else if (strcmp(key, "bottleneck_score") == 0)
				bottleneck_score = val;
			else if (strcmp(key, "pressure_score") == 0)
				pressure_score = val;
			else if (strcmp(key, "prede_is_running_score") == 0)
				prede_is_running_score = val;
			else if (strcmp(key, "schedu_score_depth") == 0)
				schedu_score_depth = val;
			else if (strcmp(key, "schedu_score_rate") == 0)
				schedu_score_rate = val;
			else if (strcmp(key, "schedu_score_s1s2_rate") == 0)
				schedu_score_s1s2_rate = val;
			else if (strchr(line, '#'))
				continue;
			else
				ERR("unknown key in score_config.txt: %s", key);
		}
	}
	fclose(fp);

	assert(last_use_score != init_score);
	assert(critical_path_score != init_score);
	assert(critical_path_score_rate != init_score);
	assert(bottleneck_score != init_score);
	assert(pressure_score != init_score);
	assert(prede_is_running_score != init_score);
	assert(schedu_score_depth >= 0);
	assert(schedu_score_rate != init_score);
	assert(schedu_score_s1s2_rate != init_score);
}

bool prede_is_running(vector<X64mc> &mcO1, int mc_idx)
{
	auto &edges = mcs_predecessor[mc_idx].edges;
	assert(edges.size() == 0);
	for (int pred : edges)
	{
		assert(mcO1[pred].status == FINISHED);

		if (mcO1[pred].status == RUNNING || mcO1[pred].status == FINISHED)
			return true;
	}

	return false;
}
static int select_pulled = 0;
int mc_select(Scope *scp, vector<X64mc> &mcO1)
{
	int can_emit_cnt = 0;
	int max_latency = 0;
	for (int i = 0; i < ready.size(); i++)
	{
		int mc_idx = ready[i].mc_idx;
		ready[i].can_emit = has_function_unit(mcO1[mc_idx].stamp);
		if (!ready[i].can_emit)
			continue;

		can_emit_cnt++;
		max_latency = std::max(max_latency, ready[i].latency);
	}
	if (can_emit_cnt == 0)
	{
		assert(running.size() > 0);
		return -1;
	}
	assert(max_latency > 0);

	for (auto &r : ready)
	{
		r.score = 0;
		if (!r.can_emit)
			continue;

		float rate = ((float) r.latency / (max_latency + 0.001));
		r.score += rate * critical_path_score_rate;

		if (r.latency == max_latency)
			r.score += critical_path_score;

		int mc_idx = r.mc_idx;
		const X64mc &mc = mcO1[mc_idx];
		MachineCodeStamp mc_stamp = mc.stamp;

		if (reamin_use_cnt(scp, mc, mc.s1) == 1)
			r.score += last_use_score;
		if (reamin_use_cnt(scp, mc, mc.s2) == 1)
			r.score += last_use_score;
		if (mc.dst != -1)	// && mc.dst not have pr
			r.score -= last_use_score;

		int pressure_delta = 1 -
		    (reamin_use_cnt(scp, mc, mc.s1) == 1)
		    - (reamin_use_cnt(scp, mc, mc.s2) == 1);

		if (pressure_delta > 0
		    && live_pr_cnt >= X64PR_MAX - 2
		    && running.size() > 0
		        )
			r.score -= pressure_score;

		bool prede_running = prede_is_running(mcO1, mc_idx);
		if (!prede_running)
			r.score -= prede_is_running_score;

		bool is_bottleneck = false;
		int bottleneck_succ = -1;
		int succ_pending_preds = 0;
		if (mcs_successor[mc_idx].edges.size() == 1)
		{
			int succ = mcs_successor[mc_idx].edges[0];
			if (mcs_predecessor[succ].edges.size() > 1)
			{
				is_bottleneck = true;
				bottleneck_succ = succ;
				succ_pending_preds = mcs_predecessor[succ].edges.size();
			}
		}

		if (is_bottleneck)
		{
			int other_pred_not_ready = 0;
			for (int pred : mcs_predecessor[bottleneck_succ].edges)
			{
				if (mcO1[pred].status == NOT_READY)
					other_pred_not_ready++;
			}
			if (other_pred_not_ready)
				r.score -= bottleneck_score * succ_pending_preds;
			else
				r.score -= bottleneck_score;
			LOG("other_pred_ready %d", other_pred_not_ready);
		}

//		int m = get_schedu_score(scp, mcO1, mc_idx);
//		LOG("get_schedu_score %d", m);
//		r.score += m;

	}

	if (running.size() > 0)
		return -1;

	float mx_score = -1e9f;
	mx_score = running.size() == 0 ? -1e9f : -1.0f;
	int idx_emit = -1;

	for (int i = 0; i < ready.size(); i++)
	{
		if (!ready[i].can_emit)
			continue;

		if (mx_score < ready[i].score)
		{
			mx_score = ready[i].score;
			idx_emit = i;
		}
	}

	if (idx_emit < 0)
		return -1;

	int mc_idx = ready[idx_emit].mc_idx;
	bool r = get_function_unit(mcO1[mc_idx].stamp);
	assert(r);

#if 1
	auto mc = mcO1[mc_idx];
	printf("schedu %d: size %lu emit %d [%s %%%d %%%d %%%d] cp=%d sc=%.3f run=%lu live=%d ",
	    select_pulled++, ready.size(), mc_idx, mc.ori_sem.c_str(), mc.dst, mc.s1, mc.s2,
	    ready[idx_emit].latency, ready[idx_emit].score, running.size(), live_pr_cnt);
	for (auto &r : ready)
		printf(" %d=%.3f(cp%d)", r.mc_idx, r.score, r.latency);
	printf("\n");
#endif

	ready.erase(ready.begin() + idx_emit);
	return mc_idx;
}

void move_to_ready(vector<X64mc> &mcO1, int i)
{
	ready.push_back({i, mcO1[i].chain_latency});
	mcO1[i].status = READY;
	for (int succ : mcs_successor[i].edges)
		not_ready_pred_cnt[succ]--;
}
void init_ready_queue(vector<X64mc> &mcO1)
{
	for (int i = 0; i < mcs_predecessor.size(); i++)
	{
		if (mcs_predecessor[i].edges.size() == 0)
			move_to_ready(mcO1, i);
	}
}
void finish_mc__update_ready_queue(Scope *scp, vector<X64mc> &mcO1, int mc_finished)
{
	for (int mc_succ : mcs_successor[mc_finished].edges)
	{
		McDepend &pred = mcs_predecessor[mc_succ];
		auto it = std::find(pred.edges.begin(), pred.edges.end(), mc_finished);
		if (it == pred.edges.end())
			print_mc_err("update_ready_queue", scp, mcO1[mc_succ], mc_succ);
		pred.edges.erase(it);

		if (pred.edges.size() == 0)
			move_to_ready(mcO1, mc_succ);
	}
}
static void update_mc_consume_cnt(Scope *scp, const X64mc &mc)
{
	update_vr_consume_cnt(scp, mc.s1);
	update_vr_consume_cnt(scp, mc.s2);
}

static void mc_schd(Scope *scp)
{
	/*
	 * 	for mc : x64mc
	 * 		if mc has no dep
	 * 			move mc to ready
	 *
	 *	for cycle
	 *		for mc : ready
	 *			select mc, critical path select, function unit limit
	 *				rm mc in ready
	 *				run mc:
	 *				mc.start_time = cycle
	 *				cp mc to x64mc_scheduled & running
	 *				if x64mc_scheduled.size == x64mc.size
	 *					break
	 *
	 *		for mc : running
	 *			if cycle >= mc.start_time + mc.latency()
	 *				rm mc in running
	 *				mv mc->edges[i] to ready if dep[i].deps == 0
	 */

//	LOG("scp %s", scp->name.c_str());
	BasicBlock *bb = scp->bb;
	vector<X64mc> &mcO1 = bb->mc_O1;
	int mcO1_size = mcO1.size();
	vector<X64mc> &mcs_schedu = bb->mc_schd;

	scp->consume_cnt_in_bb.clear();
	scp->consume_cnt_in_bb.resize(vr_size);

	live_pr_cnt = 0;
	int cycle = -1;

	not_ready_pred_cnt.resize(mcs_predecessor.size());
	for (int i = 0; i < (int) mcs_predecessor.size(); i++)
		not_ready_pred_cnt[i] = (int) mcs_predecessor[i].edges.size();

	init_ready_queue(mcO1);

	if (ready.size() == 0)
	{
		if (bb->is_entry_label)
			LOG("bb %s == 0", scp->name.c_str());
		if (mcO1.size() || scp->bb->tac_O1.size())
			ERR("%lu, %lu", mcO1.size(), scp->bb->tac_O1.size());
	}

	double t_select = 0;

	while (!running.empty() || !ready.empty())
	{
		cycle++;

#if USE_SELECT_2
		auto _s0 = std::chrono::steady_clock::now();

		int mc_idx = mc_select2(scp, mcO1);

		t_select += std::chrono::duration<double>(std::chrono::steady_clock::now() - _s0).count();
#else
			int mc_idx = mc_select(scp, mc_O1);
#endif
		if (mc_idx >= 0)
		{
			X64mc &mc = mcO1[mc_idx];
			mc.status = RUNNING;
			mc.start_cycle = cycle;
			mcs_schedu.push_back(mc);
			running.push_back(mc_idx);

#if USE_SELECT_2
			if (mc.dst >= 0)
				live_pr_cnt += 1;
			if (reamin_use_cnt(scp, mc, mc.s1) == 1)
				live_pr_cnt -= 1;
			if (reamin_use_cnt(scp, mc, mc.s2) == 1)
				live_pr_cnt -= 1;
#endif

			if (mc_info[mc.stamp].latency <= 0)
				ERR("%d, %s", mc.stamp, mc_info[mc.stamp].code);
			if (mc.s1 >= 0 && scp->use_cnt_in_bb[mc.s1] <= 0 && scp->reference_cnt_in_bb[mc.s1] <= 0)
				print_mc_err("select1", scp, mc, mc_idx);
			if (mc.s2 >= 0 && scp->use_cnt_in_bb[mc.s2] <= 0 && scp->reference_cnt_in_bb[mc.s2] <= 0)
				print_mc_err("select1", scp, mc, mc_idx);
		}

		auto _s2 = std::chrono::steady_clock::now();
		for (auto it = running.begin(); it != running.end();)
		{
			int mc_idx = *it;
			X64mc &mc = mcO1[mc_idx];
			auto stamp = mc.stamp;
			assert(mc.start_cycle >= 0);
			assert(mc_info[stamp].latency > 0);

			if (cycle >= mc.start_cycle + mc_info[stamp].latency)
			{
				free_function_unit(mc.stamp);
				finish_mc__update_ready_queue(scp, mcO1, mc_idx);

				it = running.erase(it);
				mc.status = FINISHED;
				update_mc_consume_cnt(scp, mc);

#if USE_SELECT_2
//				release_dead_vr(scp, mc, mc_idx);

//				if (mc.dst >= 0)
//					finished2[mc.dst] = 1;
//				if (mc.s1 >= 0)
//					finished2[mc.s1] = 1;
//				if (mc.s2 >= 0)
//					finished2[mc.s2] = 1;
#else
			live_pr_cnt += 1;
			live_pr_cnt -= (reamin_use_cnt(scp, mc, mc.s1) == 0);
			live_pr_cnt -= (reamin_use_cnt(scp, mc, mc.s2) == 0);
#endif
//				LOG("live_pr_cnt=%d", live_pr_cnt);
				continue;
			}
			it++;
		}
	}

	printf("[schd] mc_schd loop: cycles=%d t_select=%.3fs\n", cycle, t_select);

	if (mcs_schedu.size() != mcO1_size)
		ERR("%d %lu", mcO1_size, mcs_schedu.size());

	for (int i = 0; i < vr_size; i++)
	{
		int use = scp->use_cnt_in_bb[i];
		int consume = scp->consume_cnt_in_bb[i];
		if (use != consume)
			ERR("scp:%s, MISMATCH %s=%%%d %d!=%d", scp->name.c_str(), vr_name(i), i, use, consume);
	}

//	printf("max cycle: %d \n", cycle);

//	auto &t = *x64mc_schedu.rbegin();
//	if (t.mc_stamp != MC_RET)
//	{
//		LOG("x64mc_scheduled last: %s %s, s1 %%%d, s2 %%%d, cycle: %d-%d\n",
//		    t.asm_code().c_str(), t.ori_sem.c_str(),
//		    t.s1, t.s2,
//		    t.start_cycle, t.chain_latency);
//	}
}

static int shorten_live_range_cnt = 0;
static void shorten_live_range(Scope *scp)
{
	BasicBlock *bb = scp->bb;
	vector<X64mc> &mcs_schedu = bb->mc_schd;
	int n = mcs_schedu.size();

	for (int i = n - 1; i >= 0; i--)
	{
		int dst = mcs_schedu[i].dst;
		if (dst < 0)
			continue;

		int first_use = -1;
		for (int j = i + 1; j < n; j++)
		{
			if (mcs_schedu[j].s1 == dst || mcs_schedu[j].s2 == dst)
			{
				first_use = j;
				break;
			}
		}

		if (first_use == -1)
			continue;

		if (first_use - i <= 2)
			continue;

		int s1 = mcs_schedu[i].s1;
		int s2 = mcs_schedu[i].s2;

		bool s1_imm = s1 < 0 || (vr_ast(s1)->symb_stamp & SYMB_IMMEDIATE);
		bool s2_imm = s2 < 0 || (vr_ast(s2)->symb_stamp & SYMB_IMMEDIATE);

		int s1_last = -1;
		int s2_last = -1;
		for (int k = i + 1; k < n; k++)
		{
			if (!s1_imm && (mcs_schedu[k].s1 == s1 || mcs_schedu[k].s2 == s1))
				s1_last = k;
			if (!s2_imm && (mcs_schedu[k].s1 == s2 || mcs_schedu[k].s2 == s2))
				s2_last = k;
		}

		int p_max = first_use - 1;
		if (!s1_imm)
			p_max = std::min(p_max, s1_last);
		if (!s2_imm)
			p_max = std::min(p_max, s2_last);

		if (p_max - i <= 2)
			continue;

		X64mc def_mc = mcs_schedu[i];
		mcs_schedu.erase(mcs_schedu.begin() + i);
		mcs_schedu.insert(mcs_schedu.begin() + p_max, def_mc);
		shorten_live_range_cnt++;
	}
}
static void mark_schd(const char *name, std::chrono::steady_clock::time_point &t0, BasicBlock *bb)
{
	auto t1 = std::chrono::steady_clock::now();
	double d = std::chrono::duration<double>(t1 - t0).count();
	printf("[schd] %-28s +%.3fs (n=%zu)\n", name, d, bb->mc_O1.size());
	t0 = t1;
}
static void _schedule(Scope *scp)
{
	select_pulled = 0;
	BasicBlock *bb = scp->bb;

	if (bb->mc_O1.size())
	{
		auto t0 = std::chrono::steady_clock::now();

		gen_use_def_chain(bb->mc_O1, scp);
		mark_schd("gen_use_def_chain", t0, bb);
//		dump_chain(bb->mcO1);
		gen_schd_chain_latency(bb->mc_O1);
		mark_schd("gen_schd_chain_latency", t0, bb);

#if SCHD_BACKWARD
		mc_schd_backward(scp);
		mark_schd("mc_schd_backward", t0, bb);
#else
		mc_schd(scp);
		mark_schd("mc_schd", t0, bb);
#endif
//		bb->mc_schedu = bb->mcO1;
		shorten_live_range(scp);
		mark_schd("shorten_live_range", t0, bb);
	}

	for (Scope *p : scp->clds)
		_schedule(p);
}
void schedule()
{
	read_config();
	clear_all_vr_consume_cnt(&file_scp);
	shorten_live_range_cnt = 0;

	_schedule(&file_scp);
	printf("shorten_live_range_cnt=%d \n", shorten_live_range_cnt);

#if !SCHD_BACKWARD
	extern long g_sel2_calls, g_sel2_ready_sum, g_sel2_ready_max;
	extern double g_sel2_loop_t;
	printf("[schd] mc_select2: calls=%ld ready_sum=%ld ready_avg=%.1f ready_max=%ld loop_t=%.3fs\n",
	    g_sel2_calls, g_sel2_ready_sum,
	    (double) g_sel2_ready_sum / (g_sel2_calls + 1),
	    g_sel2_ready_max, g_sel2_loop_t);
#endif

//	printf("\n========== mc schedu ==========\n");
	auto t0 = std::chrono::steady_clock::now();
//	dump_mc(&file_scp, "O1_schedu");
	auto t1 = std::chrono::steady_clock::now();
	printf("[schd] dump_mc +%.3fs\n", std::chrono::duration<double>(t1 - t0).count());
}
