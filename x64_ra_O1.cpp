/*
 * asymmetric_peak_valley_regalloc.cpp
 *
 *  Created on: 2026年9月26日
 *      Author: x
 */

#include "frontend.h"
#include "x64_back_end.h"
#include "basic_block.h"
#include <cmath>
#include <algorithm>
#include <chrono>

static void spill_vr(int vr, Scope *scp, vector<X64mc> &mcs, const string &tag = "")
{
	if(vr == INVALID_VR)
		return;

	spill_vr(O1, scp, vr_state, pr_state, vr, mcs, tag);
}

int get_free_pr_num(const vector<PrState> &prst, int reserved_pr)
{
	int free_pr = 0;
	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		int vr = prst[pr].vr;
		if (vr == INVALID_VR && pr != reserved_pr)
			free_pr++;
	}
	return free_pr;
}

static int get_pr_wave(BasicBlock *bb, int mc_idx, int expect_pr, int reserved_pr_mask)
{
	X64mc &mc = bb->mc_schd[mc_idx];

	if(expect_pr != X64PR_MAX && pr_state[expect_pr].vr == INVALID_VR
	   && !(reserved_pr_mask & (1 << expect_pr)))
		return expect_pr;

	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		if (pr_state[pr].vr == INVALID_VR && !(reserved_pr_mask & (1 << pr)))
			return pr;
	}

	float min_score = 100000;
	int min_score_vr = INVALID_VR;

	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		if (reserved_pr_mask & (1 << pr))
			continue;

		int vr = pr_state[pr].vr;
		if (vr == mc.dst
		    || vr == mc.s1
		    || vr == mc.s2)
			continue;

		// if a vr did not appear in bb, it's score.size() is 0
		float score;
		if (bb_vr_wave[vr].score.empty())
			score = 0.0;
		else
			score = bb_vr_wave[vr].score[mc_idx];

		if(vr_state[vr].dirty)
			score += 0.5;

		if (score < min_score)
		{
			min_score = score;
			min_score_vr = vr;
		}

//		LOG("%s=%%%d score=%f", vr_name(vr), vr, score);

	}
	assert(min_score_vr != INVALID_VR);

//	LOG("min_score_vr %s=%%%d score=%.2f \n", vr_name(min_score_vr), min_score_vr, min_score);

	int pr = vr_state[min_score_vr].pr;
	spill_vr(min_score_vr, bb->scp, bb->mc_raO1, "");
	return pr;
}

// 记录当前已建立 use 位置索引的 bb，以及每个 vr 在 mc_schedu 中被使用的位置
static BasicBlock *g_use_pos_bb = nullptr;
static vector<vector<int>> g_vr_use_pos;

static void build_use_pos(BasicBlock *bb)
{
	if (g_use_pos_bb == bb)
		return;
	g_use_pos_bb = bb;

	auto &mcs = bb->mc_schd;
	g_vr_use_pos.assign(vr_size, {});
	for (int i = 0; i < (int)mcs.size(); i++)
	{
		const X64mc &m = mcs[i];
		if (m.dst >= 0 && m.dst < vr_size) g_vr_use_pos[m.dst].push_back(i);
		if (m.s1 >= 0 && m.s1 < vr_size) g_vr_use_pos[m.s1].push_back(i);
		if (m.s2 >= 0 && m.s2 < vr_size) g_vr_use_pos[m.s2].push_back(i);
	}
}

// vr 在 mc_idx 之后的下一次使用位置，没有则返回 total
static int next_use_after(int vr, int mc_idx, int total)
{
	auto &pos = g_vr_use_pos[vr];
	auto it = std::upper_bound(pos.begin(), pos.end(), mc_idx);
	return (it == pos.end()) ? total : *it;
}

int get_pr_max_next_use(BasicBlock *bb, int mc_idx, int expect_pr, int reserved_pr_mask)
{
	build_use_pos(bb);

	X64mc &mc = bb->mc_schd[mc_idx];

	if (expect_pr != X64PR_MAX && pr_state[expect_pr].vr == INVALID_VR
	    && !(reserved_pr_mask & (1 << expect_pr)))
		return expect_pr;

	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		if (pr_state[pr].vr == INVALID_VR && !(reserved_pr_mask & (1 << pr)))
			return pr;
	}

	int total = bb->mc_schd.size();
	int victim_pr = -1;
	int victim_dist = -1;

	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		if (reserved_pr_mask & (1 << pr))
			continue;

		int vr = pr_state[pr].vr;
		if (vr == INVALID_VR
		    || vr == mc.dst
		    || vr == mc.s1
		    || vr == mc.s2)
			continue;

		int dist = next_use_after(vr, mc_idx, total);

		if (dist > victim_dist
		    || (dist == victim_dist && victim_pr >= 0
		        && !vr_state[vr].dirty && vr_state[pr_state[victim_pr].vr].dirty))
		{
			victim_dist = dist;
			victim_pr = pr;
		}
	}

	assert(victim_pr != -1);

	int vr = pr_state[victim_pr].vr;
	spill_vr(vr, bb->scp, bb->mc_raO1, "");
	return victim_pr;
}

int check_dead_vr(Scope *scp, vector<X64mc> &mcs, int vr)
{
	if (vr < 0)
		return X64PR_MAX;

	Ast *declare_at = declare_record.ast[vr];
	Symbol *symb = declare_at->symb;

//	LOG("scp=%d, %s %%%d name=%s, bb: %d %d, symb: %d %d",
//	    scp->id, is_private_symb(scp, vr) ? "private" : "outer  ",
//	    vr, symb->src.c_str(),
//	    scp->use_cnt_in_bb[vr], scp->consume_cnt_in_bb[vr],
//	    symb->use_cnt, symb->consume_cnt);

	int pr = vr_state[vr].pr;

	if (pr != X64PR_MAX
	    && vr_consume_cnt[vr] >= vr_use_cnt[vr])
	{
		if(vr_consume_cnt[vr] != vr_use_cnt[vr])
			ERR("%s, %s=%%%d, bb: %d %d, ssa_cnt: %d %d", scp->name.c_str(), vr_name(vr), vr,
			    scp->use_cnt_in_bb[vr], scp->consume_cnt_in_bb[vr],
			    vr_use_cnt[vr], vr_consume_cnt[vr]);

		if (scp->use_cnt_in_bb[vr] != scp->consume_cnt_in_bb[vr])
			ERR("%s, %%%d, bb: %d %d, ssa_cnt: %d %d", scp->name.c_str(), vr,
			    scp->use_cnt_in_bb[vr], scp->consume_cnt_in_bb[vr],
			    vr_use_cnt[vr], vr_consume_cnt[vr]);

		spill_vr(vr, scp, mcs, " check_dead_vr");
		return pr;
	}

	return X64PR_MAX;
}

static void check_bb_use_cnt(Scope *scp, int target_symb_stamp = SYMB_ALL)
{
	for (int vr = 0; vr < vr_size; vr++)
	{
		Ast *declare_at = declare_record.ast[vr];
		Symbol *symb = declare_at->symb;
		bool is_private = is_private_symb(scp, vr);

		if (!is_private && ((target_symb_stamp & SYMB_PRIVATE) || (target_symb_stamp & SYMB_PRIVATE_transient)))
			return;

		if (is_private && (target_symb_stamp & SYMB_OUTER))
			return;

		int use = scp->use_cnt_in_bb[vr];
		int consume = scp->consume_cnt_in_bb[vr];
		if (use != consume)
		{
			Ast *ast = declare_record.ast[vr];
			LOG("MISMATCH  scp=%s vr=%%%d name=%s, use=%d consume=%d stamp=%d",
			    scp->name.c_str(), vr, symb->src.c_str(), use, consume, ast->symb->stamp);
			ERR("%%%d, %d %d", vr, use, consume);
		}
	}
}
void check_pr_vr_consistency()
{
	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		int vr = pr_state[pr].vr;
		if (vr == INVALID_VR)
			continue;

		if (vr_state[vr].pr != pr)
		{
			Ast *declare = declare_record.ast[vr];
			ERR("  MISMATCH pr2vr[R%d].vr=%%%d(%s) but vr2pr[%%%d].pr=%d\n",
			    pr, vr, declare ? declare->tk.src.c_str() : "?", vr, vr_state[vr].pr);
		}
	}
	for (int vr = 0; vr < vr_size; vr++)
	{
		int pr = vr_state[vr].pr;
		if (pr >= X64PR_MAX)
			continue;

		if (pr_state[pr].vr != vr)
		{
			Ast *declare = declare_record.ast[vr];
			ERR("  MISMATCH vr2pr[%%%d(%s)].pr=R%d but pr2vr[R%d].vr=%%%d\n",
			    vr, declare ? declare->tk.src.c_str() : "?", pr, pr, pr_state[pr].vr);
		}
	}
}

static int get_pr(int expect, BasicBlock *bb, int mc_idx, int vr, int u, int reserved_pr_mask = 0)
{
	return get_pr(O1, bb->scp, expect, bb->mc_raO1, bb, mc_idx, vr, u, false, reserved_pr_mask);
}
static int get_pr_alloc_imm(BasicBlock *bb, int mc_idx, int vr, int reserved_pr_mask = 0)
{
	return get_pr_alloc_imm(O1, bb->scp, bb->mc_raO1, bb, mc_idx, vr, reserved_pr_mask);
}

static void swap_operand(X64mc &mc)
{
	std::swap(mc.s1, mc.s2);
	std::swap(mc.pr1, mc.pr2);
}
static int update_vr_consume_cnt__check_dead_vr(Scope *scp, X64mc &mc, vector<X64mc> &mcs)
{
	int expect1 = X64PR_MAX;
	int expect2 = X64PR_MAX;

	if(mc.s1 >= 0)
	{
		update_vr_consume_cnt(scp, mc.s1);
		expect1 = check_dead_vr(scp, mcs, mc.s1);
	}
	if(mc.s2 >= 0)
	{
		update_vr_consume_cnt(scp, mc.s2);
		expect2 = check_dead_vr(scp, mcs, mc.s2);
	}

	if(expect1 != X64PR_MAX)
		return expect1;
	if(expect2 != X64PR_MAX)
		return expect2;
	return X64PR_MAX;
}

void ra_O1__mc(Scope *scp, BasicBlock *bb, const X64mc &schedued, int i)
{
	vector<X64mc> &mcs = bb->mc_raO1;
	X64mc mc = schedued;
	int expect1 = X64PR_MAX;
	int expect2 = X64PR_MAX;
	int expect = X64PR_MAX;

	switch (mc.stamp)
	{
	case MC_ASSIGN:
		if (mc.dst == mc.s1)
			break;

		mc.pr1 = get_pr(expect, bb, i, mc.s1, VR_USAGE_READ);
		expect = update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);

		mc.pr_dst = get_pr(expect, bb, i, mc.dst, VR_USAGE_WRITE);
		mcs.push_back(mc);
		break;

	case MC_ADD:
		case MC_IMUL:
		mc.pr1 = get_pr_alloc_imm(bb, i, mc.s1);
		mc.pr2 = get_pr(expect, bb, i, mc.s2, VR_USAGE_READ);

		expect = update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);
		mc.pr_dst = get_pr(expect, bb, i, mc.dst, VR_USAGE_WRITE);

		if(mc.pr_dst == mc.pr2)
			swap_operand(mc);

		mcs.push_back(mc);
		break;

	case MC_SUB:
		if(mc.s1 == mc.s2)
		{
			expect = update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);
			mc.pr_dst = get_pr(expect, bb, i, mc.dst, VR_USAGE_WRITE);

			X64mc li_mc(MC_LI, mc.dst);
			li_mc.pr1 = mc.pr_dst;
			li_mc.const_num = 0;
			li_mc.ori_sem = "li 0 (s1-s2)";
			mcs.push_back(li_mc);

			break;
		}

		mc.pr1 = get_pr_alloc_imm(bb, i, mc.s1);
		mc.pr2 = get_pr(expect, bb, i, mc.s2, VR_USAGE_READ);

		expect = update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);
		mc.pr_dst = get_pr(expect, bb, i, mc.dst, VR_USAGE_WRITE);

		if(mc.pr_dst == mc.pr2)
		{
//			if(mc.pr1 == mc.pr2)
//			{
//				X64mc li_mc(MC_LI, mc.dst);
//				li_mc.pr1 = mc.pr_dst;
//				li_mc.const_num = 0;
//				li_mc.ori_sem = "li 0 (s1-s2)";
//				mcs.push_back(li_mc);
//				break;
//			}
			X64mc neg_mc(MC_NEG, mc.s2);
			neg_mc.pr1 = mc.pr2;
			mcs.push_back(neg_mc);

			mc.stamp = MC_ADD;
			swap_operand(mc);
//			LOG("swap sub, %s=%%%d %s=%%%d", vr_name(mc.s1), mc.s1, vr_name(mc.s2), mc.s2);
		}

		mcs.push_back(mc);
		break;

	case MC_CMP_E:
		case MC_CMP_NE:
		case MC_CMP_L:
		case MC_CMP_LE:
		case MC_CMP_G:
		case MC_CMP_GE:
		mc.pr1 = get_pr_alloc_imm(bb, i, mc.s1);
		mc.pr2 = get_pr(expect, bb, i, mc.s2, VR_USAGE_READ);

		expect = update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);

		if (vr_use_cnt[mc.dst] > 0)
			mc.pr_dst = get_pr(expect, bb, i, mc.dst, VR_USAGE_WRITE);

		mcs.push_back(mc);
		break;

	case MC_DIV:
	{
		spill_vr(pr_state[EAX].vr, scp, mcs, "");
		spill_vr(pr_state[EDX].vr, scp, mcs, "");
		int mask = (1 << EAX) | (1 << EDX);

		mc.pr1 = get_pr(expect, bb, i, mc.s1, VR_USAGE_READ, mask);
		mc.pr2 = get_pr_alloc_imm(bb, i, mc.s2, mask);

		expect = update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);
		mc.pr_dst = get_pr(expect, bb, i, mc.dst, VR_USAGE_WRITE, mask);

		mcs.push_back(mc);
		break;
	}

	case MC_TEST:
		mc.pr1 = get_pr_alloc_imm(bb, i, mc.s1);
		update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);
		mcs.push_back(mc);
		break;

	case MC_SAVE_RET:
		mc.pr1 = get_pr(expect, bb, i, mc.s1, VR_USAGE_READ);
		update_vr_consume_cnt__check_dead_vr(scp, mc, mcs);
		mcs.push_back(mc);
		break;

	default:
		ERR("%d \n", mc.stamp);
		break;
	}
}

void ra_O1_regular_scope(Scope *scp)
{
	//	LOG("scp %s", scp->name.c_str());
	BasicBlock *bb = scp->bb;

	if (scp->sem_stamp == SEM_FUNC_DEFINE)
	{
		if (scp->arg.size() == 1)
		{
			int vr = scp->arg[0];

			assert(vr_state[vr].pr == X64PR_MAX);
			assert(pr_state[EDI].vr == INVALID_VR);

			vr_state[vr].pr = EDI;
			vr_state[vr].u = VR_USAGE_WRITE;
			vr_state[vr].dirty = 1;

			pr_state[EDI].vr = vr;
		}
	}

	for (int i = 0; i < bb->mc_schd.size(); i++)
	{
		const X64mc &mc = bb->mc_schd[i];

		ra_O1__mc(scp, bb, mc, i);
//		update_mc_consume_cnt(scp, mc);
//
//		check_dead_vr(scp, bb->x64mc_alloc_wave, mc.dst);
//		check_dead_vr(scp, bb->x64mc_alloc_wave, mc.s1);
//		check_dead_vr(scp, bb->x64mc_alloc_wave, mc.s2);

//		check_pr_vr_consistency();
	}

	for (Scope *p : scp->clds)
		ra_O1(p);
}
void ra_O1(Scope *scp)
{
	//	LOG("scp %s", scp->name.c_str());
	scp->consume_cnt_in_bb.clear();
	scp->consume_cnt_in_bb.resize(vr_size);
	BasicBlock *bb = scp->bb;
	bb->mc_raO1.clear();

//	init_wave(bb);
//	gen_wave(bb);
//	dump_wave(bb);

	if (scp->sem_stamp == SEM_WHILE)
		ra_O1_while(scp);
	else if (scp->sem_stamp == SEM_CONTINUE || scp->sem_stamp == SEM_BREAK)
	{
		ra_O1_regular_scope(scp);
		ra_O1_continue_break_save_vr_state(scp);
	}
	else if (scp->sem_stamp == SEM_IF)
		ra_O1_if(scp);
	else
		ra_O1_regular_scope(scp);
}

static void elimicate_copy(Scope *scp)
{
	BasicBlock *bb = scp->bb;
	auto &mcs = bb->mc_raO1;

	for (int i = 0; i < mcs.size(); i++)
	{
		const auto &mc = mcs[i];
		if(mc.stamp == MC_ASSIGN && mc.pr_dst == mc.pr1)
		{
			mcs.erase(mcs.begin() + i);
			continue;
		}

		i++;
	}

	for (Scope *p : scp->clds)
		elimicate_copy(p);
}
static long g_fold_ld_cnt = 0;
static long g_fold_scan1 = 0;
static long g_fold_scan2 = 0;
static long g_fold_succ = 0;
static int fold_consecutive_ld_use_victim_cnt = 0;
static void fold_consecutive_ld_use_victim(Scope *scp)
{
	// if mc[i] == ld(pr_a, a.ld_off)
	// && next use a only once "pr_dst = op pr_a, pr_b" or "pr_dst = op pr_b, pr_a"
	// && next use a == victim(a)
	// && pr_dst != pr_a
	// && pr_dst != pr_b :
	// do:
	// check mc[i-1] must == ra(a, pr_a), emit ERR() if not
	// find a.next_mc mc[use_a]
	// find a.next_mc, must be victim, skip if not
	// do:
	// mc[i]: ld(pr_a, ld_off) -> ld(pr_dst, ld_off)
	// move ld(pr_dst, ld_off) to just before mc[use_a]
	// mc[use_a]: pr_a -> pr_dst
	// rm victim(a)

	BasicBlock *bb = scp->bb;
	auto &mcs = bb->mc_raO1;

	// Pending insertions keyed by stable index into mcs (use_idx).
	// Because mcs is never shifted during detection, indices stay valid;
	// inserted ra/ld/neg never participate in later scans (either they use
	// a different vr, or for the same vr they sit before the next ld), so
	// deferring the actual splice keeps semantics identical to in-place insert.
	std::vector<std::vector<X64mc>> pend(mcs.size());

	for (int i = 0; i < (int)mcs.size(); i++)
	{
		X64mc &ld = mcs[i];
		if (ld.stamp != MC_LD)
			continue;

		g_fold_ld_cnt++;

		int a = ld.s1;
		int pr_a = ld.pr1;

		// check mc[i-1] must == ra(a, pr_a), emit ERR() if not
		if (i - 1 < 0)
			continue;

		X64mc &ra_mc = mcs[i - 1];
		if (ra_mc.stamp != MC_ra || ra_mc.s1 != a || ra_mc.pr1 != pr_a)
			continue;

		// find a.next_use mc[use_a]: first add/sub/imul that uses vr a
		int use_idx = -1;
		int pr_dst = -1;
		int pr_b = -1;
		bool a_in_pr1 = false;
		for (int j = i + 1; j < (int)mcs.size(); j++)
		{
			g_fold_scan1++;
			X64mc &m = mcs[j];
			if (m.s1 == a)
			{
				use_idx = j;
				pr_dst = m.pr_dst;
				pr_b = m.pr2;
				a_in_pr1 = true;
				break;
			}
			if (m.s2 == a)
			{
				use_idx = j;
				pr_dst = m.pr_dst;
				pr_b = m.pr1;
				a_in_pr1 = false;
				break;
			}
		}
		if (use_idx == -1)
			continue;

		X64mc &m = mcs[use_idx];
		if (!(m.stamp == MC_ADD || m.stamp == MC_SUB || m.stamp == MC_IMUL))
			continue;

		// pr_dst != pr_a && pr_dst != pr_b
		if (pr_dst == pr_a || pr_dst == pr_b)
			continue;

		// find a.next_mc must be victim(a) after use_a
		int victim_idx = -1;
		for (int j = use_idx + 1; j < (int)mcs.size(); j++)
		{
			g_fold_scan2++;
			X64mc &m = mcs[j];
			if (m.s1 == a || m.s2 == a)
			{
				if (m.stamp == MC_victim && m.ori_sem.find("check_dead_vr") == string::npos)
					victim_idx = j;

				break;
			}
		}
		if (victim_idx == -1)
			continue;

		X64mc &use_mc = mcs[use_idx];

		int ld_off = ld.ld_off;

		// mark original ra(a, pr_a), ld, victim(a) for removal
		mcs[i - 1].stamp = MC_INVALID;
		ld.stamp = MC_INVALID;
		mcs[victim_idx].stamp = MC_INVALID;
		fold_consecutive_ld_use_victim_cnt++;

		X64mc new_ra(MC_ra, a);
		new_ra.pr1 = pr_dst;
		new_ra.ori_sem = string("ra new_ra ") + pr_name(pr_dst);

		X64mc new_ld(MC_LD, a);
		new_ld.pr1 = pr_dst;
		new_ld.ld_off = ld_off;
		new_ld.ori_sem = "memory ld new_ld";

		if (!a_in_pr1 && use_mc.stamp == MC_SUB)
		{
			// a is the subtrahend (s2): pr_dst = s1 - a
			//   ld  pr_dst, [a]
			//   neg pr_dst          ; pr_dst = -a
			//   add pr_dst, s1_reg  ; pr_dst = s1 + (-a)
			use_mc.stamp = MC_ADD;
			swap_operand(use_mc);   // pr1 <- old pr2(a), pr2 <- old pr1(s1)
			use_mc.pr1 = pr_dst;

			X64mc new_neg(MC_NEG, a);
			new_neg.pr1 = pr_dst;
			new_neg.ori_sem = "neg (sub fold)";

			g_fold_succ++;
			auto &q = pend[use_idx];
			q.push_back(std::move(new_ra));
			q.push_back(std::move(new_ld));
			q.push_back(std::move(new_neg));
		}
		else if (use_mc.stamp == MC_ADD || use_mc.stamp == MC_SUB || use_mc.stamp == MC_IMUL)
		{
			// a in pr1, or ADD/IMUL with a in pr2 (commutative)
			if (!a_in_pr1)
				swap_operand(use_mc);

			use_mc.pr1 = pr_dst;

			if(use_mc.s2 == use_mc.s1)
				use_mc.pr2 = pr_dst;

			g_fold_succ++;
			auto &q = pend[use_idx];
			q.push_back(std::move(new_ra));
			q.push_back(std::move(new_ld));
		}
	}

	// Single-pass rebuild: emit pending inserts at their target index, then the
	// surviving original instruction (skipping the ones marked MC_INVALID).
	size_t extra = 0;
	for (auto &q : pend)
		extra += q.size();
	std::vector<X64mc> out;
	out.reserve(mcs.size() + extra);
	for (int i = 0; i < (int)mcs.size(); i++)
	{
		if (!pend[i].empty())
			for (auto &e : pend[i])
				out.push_back(std::move(e));
		if (mcs[i].stamp != MC_INVALID)
			out.push_back(std::move(mcs[i]));
	}
	mcs.swap(out);

	for (Scope *p : scp->clds)
		fold_consecutive_ld_use_victim(p);
}
static void time_raO1(const char *name)
{
	static std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
	auto t1 = std::chrono::steady_clock::now();
	double d = std::chrono::duration<double>(t1 - t0).count();
	printf("[raO1] %-28s +%.3fs\n", name, d);
	t0 = t1;
}
void reg_alloc_O1()
{
	find_while_used_outer_symb(&file_scp);

	printf("========== while_outer_use_cnt ==========\n");
	dump_while_used_outer_symb(&file_scp);
	printf("====================\n");

	////////////////////////////
	printf("\n======================== ra O1 ========================\n");

	clear_all_vr_consume_cnt(&file_scp);
	bb_vr_wave.clear();
	bb_vr_wave.resize(vr_size);

	vr_state.clear();
	vr_state.resize(vr_size, {X64PR_MAX, VR_USAGE_INVALID});
	pr_state.clear();
	pr_state.resize(X64PR_MAX, {INVALID_VR});

	declare_record.vr_lazy_off.assign(vr_size, -1);
	declare_record.next_spill_off = 5 * 16;

	time_raO1("setup");
	ra_O1(&file_scp);
	time_raO1("ra_O1");

	elimicate_copy(&file_scp);
	time_raO1("elimicate_copy");

	fold_consecutive_ld_use_victim(&file_scp);
	printf("[raO1] fold: fold_consecutive_ld_use_victim_cnt=%d, ld=%ld scan1=%ld scan2=%ld succ=%ld\n",
		fold_consecutive_ld_use_victim_cnt, g_fold_ld_cnt, g_fold_scan1, g_fold_scan2, g_fold_succ);
	time_raO1("fold_consecutive_ld_use_victim");

	check_vr_consume_cnt(&file_scp);
	time_raO1("check_vr_consume_cnt");

	dump_asm("a1.s");
	time_raO1("dump_asm");
}