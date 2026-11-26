/*
 * a.cpp
 *
 *  Created on: 2026�?�?�?
 *      Author: x
 */

#include "frontend.h"
#include "x64_back_end.h"
#include "basic_block.h"

static bool is_callee_saved_pr_raw(int pr)
{
	switch (pr)
	{
	case EBX:
	case R12D:
	case R13D:
	case R14D:
	case R15D:
		return true;
	}

	return false;
}

bool is_callee_saved_pr(int pr)
{
	return is_callee_saved_pr_raw(pr);
}

bool need_prologue_save_pr(const vector<X64mc> &mcs, int pr)
{
	if (!is_callee_saved_pr_raw(pr))
		return false;

	for (const X64mc &mc : mcs)
	{
		if (mc.pr1 != pr && mc.pr2 != pr && mc.pr_dst != pr)
			continue;

		if (mc.stamp == MC_ra)
			return true;
	}

	return false;
}

const char* pr_name(int pr)
{
	switch (pr)
	{
	case EAX:
		return "eax";
	case ECX:
		return "ecx";
	case EDX:
		return "edx";
	case EBX:
		return "ebx";
	case ESI:
		return "esi";
	case EDI:
		return "edi";
	case R8D:
		return "r8d";
	case R9D:
		return "r9d";
	case R10D:
		return "r10d";
	case R11D:
		return "r11d";
	case R12D:
		return "r12d";
	case R13D:
		return "r13d";
	case R14D:
		return "r14d";
	case R15D:
		return "r15d";
	case PR_IMM:
		return "pr_imm";
	}

	ERR("no byte register");
	return 0;
}

const char* pr_name_64(int pr)
{
	switch (pr)
	{
	case EAX:
		return "rax";
	case ECX:
		return "rcx";
	case EDX:
		return "rdx";
	case EBX:
		return "rbx";
	case ESI:
		return "rsi";
	case EDI:
		return "rdi";
	case R8D:
		return "r8";
	case R9D:
		return "r9";
	case R10D:
		return "r10";
	case R11D:
		return "r11";
	case R12D:
		return "r12";
	case R13D:
		return "r13";
	case R14D:
		return "r14";
	case R15D:
		return "r15";
	}

	ERR("no 64 bit register");
	return 0;
}

const char* pr_name_byte(int pr){
	switch (pr)
	{
	case EAX:
		return "al";
	case ECX:
		return "cl";
	case EDX:
		return "dl";
	case EBX:
		return "bl";
	case ESI:
		return "sil";
	case EDI:
		return "dil";
	case R8D:
		return "r8b";
	case R9D:
		return "r9b";
	case R10D:
		return "r10b";
	case R11D:
		return "r11b";
	case R12D:
		return "r12b";
	case R13D:
		return "r13b";
	case R14D:
		return "r14b";
	case R15D:
		return "r15b";
	}

	ERR("no byte register");
	return 0;
}

vector<VrState> vr_state;
vector<PrState> pr_state(X64PR_MAX, {INVALID_VR});

extern CmpToCmp fake_cmp_mc_to_real_mc[];

const char* pr_name_asm(int pr, int vr)
{
	if (pr == PR_IMM)
	{
		static string s;
		s = to_string(declare_record.ast[vr]->const_value);
		return s.c_str();
	}
	assert(pr != X64PR_MAX);
	return pr_name(pr);
}

void spill_vr(
    enum Optimize_level method,
    Scope *scp,
    vector<VrState> &vr_st,
    vector<PrState> &pr_st,
    int vr, vector<X64mc> &mcs,
    const string &_tag)
{
	int &pr = vr_st[vr].pr;
	int &u = vr_st[vr].u;
	bool &dirty = vr_st[vr].dirty;

	Ast *p = declare_record.ast[vr];
	if (pr > X64PR_MAX)
	{
//		LOG("vr=%%%d, pr=%d", vr, pr);
		assert(p->sem_stamp == SEM_IMMEDIATE && pr == PR_IMM);
		assert(dirty == false);
		return;
	}

	if (pr == X64PR_MAX)
		return;

	if (u == VR_USAGE_INVALID || pr_st[pr].vr != vr)
		ERR("pr=%d, u=%d, pr_st[%d].vr=%d != %d", pr, u, pr, pr_st[pr].vr, vr);

//	string tag = string(" ") + vr_name(vr) + " %" + to_string(vr)
//	    + " " + pr_name(pr) + " " + _tag;

	// MC_victim
	X64mc mc(MC_victim, vr);
	mc.pr1 = (int) pr;
	mc.ori_sem = string("victim ") + _tag + ", " + pr_name(pr);
	mcs.push_back(mc);

	if (method == O0 ||
	    (/*p->sem_stamp != SEM_CONST_NUM &&*/
	    method == O1 && dirty
	        && vr_consume_cnt[vr] < vr_use_cnt[vr]))
	{
		X64mc mc(MC_ST, vr);
		mc.pr1 = (int) pr;
		mc.ori_sem = string("memory spill ") + _tag;
		mc.st_off = (method == O0) ? vr_off(vr) : declare_record.get_vr_off_O1(vr, scp);
		mcs.push_back(mc);
	}

	pr_st[pr].vr = INVALID_VR;
	pr = X64PR_MAX;
	u = VR_USAGE_INVALID;
	dirty = false;
}

static void spill_vr(int vr, vector<X64mc> &mcs)
{
	spill_vr(O0, nullptr, vr_state, pr_state, vr, mcs);
}
static void spill_vr(const X64mc &mc, vector<X64mc> &mcs)
{
	if (mc.dst >= 0)
		spill_vr(mc.dst, mcs);

	if (mc.s1 >= 0 && mc.s1 == mc.s2)
	{
		spill_vr(mc.s1, mcs);
		return;
	}

	if (mc.s1 >= 0)
		spill_vr(mc.s1, mcs);
	if (mc.s2 >= 0)
		spill_vr(mc.s2, mcs);
}

static int get_pr_O0(int expect_pr, int reserved_pr_mask)
{
	if (expect_pr != X64PR_MAX && pr_state[expect_pr].vr == INVALID_VR
	    && !(reserved_pr_mask & (1 << expect_pr)))
		return expect_pr;

	for (int i = 0; i < X64PR_MAX; i++)
	{
		if (pr_state[i].vr == INVALID_VR && !(reserved_pr_mask & (1 << i)))
			return i;
	}

	ERR("-O0");
	return X64PR_MAX;
}

//int (*func_get_pr)();
int get_pr(enum Optimize_level method,
    Scope *scp,
	int expect,
    vector<X64mc> &mcs, BasicBlock *bb, int mc_idx,
    int vr, int u,
    bool alloc_immediate,
    int reserved_pr_mask)
{
	Ast *p = declare_record.ast[vr];
	if (p->sem_stamp == SEM_IMMEDIATE)
	{
		assert(u == VR_USAGE_READ);

		if (!alloc_immediate)
		{
			vr_state[vr].pr = PR_IMM;
			vr_state[vr].u = VR_USAGE_READ;

			return PR_IMM;
		}
		else
		{
			vr_state[vr].pr = X64PR_MAX;
		}
	}

	/*
	 * todo
	 * mc_assign %1, %1
	 * s1 == s2
	 */
	assert(u != VR_USAGE_INVALID);
	bool need_load = 0;

	int cur_pr = vr_state[vr].pr;
	if (cur_pr >= 0 && cur_pr < X64PR_MAX
	    && (reserved_pr_mask & (1 << cur_pr)))
	{
		spill_vr(method, scp, vr_state, pr_state, vr, mcs, " reserved_pr");
	}

	if (vr_state[vr].pr == X64PR_MAX)
	{
		int pr = X64PR_MAX;

		if (method == O0)
			pr = get_pr_O0(expect, reserved_pr_mask);
		else if (method == O1)
			pr = get_pr_max_next_use(bb, mc_idx, expect, reserved_pr_mask);
//			pr = get_pr_wave(bb, mc_idx, expect, reserved_pr_mask);
		else
			ERR();

		// MC_ra
		X64mc mc(MC_ra, vr);
		mc.pr1 = pr;
//		mc.ori_sem = string("ra ") + vr_name(vr) + " %" + to_string(vr) + " " + pr_name(pr);
		mc.ori_sem = string("ra ") + pr_name(pr);
		mcs.push_back(mc);

		assert(pr != X64PR_MAX);

		vr_state[vr].pr = pr;
		vr_state[vr].u = u;
		vr_state[vr].dirty = u & VR_USAGE_WRITE;
		pr_state[pr].vr = vr;
		need_load = (u & VR_USAGE_READ);
	}
	else
	{
		vr_state[vr].dirty |= (u & VR_USAGE_WRITE);

//		if (!(vr_state[vr].u & VR_USAGE_READ) && (u & VR_USAGE_READ))
//		{

		/*
		 * it will be not ok in a=a+1,
		 * but now,  a=a+1;  ->  t=a+1;  a=t;
		 * error will happen when not use t, unless alloc the 2nd a first
		 *
		 */
//			need_load = 1;
//		}
	}

	vr_state[vr].u |= u;

	if (need_load)
	{
		Ast *p = declare_record.ast[vr];
		if (p->sem_stamp == SEM_IMMEDIATE)
		{
			X64mc mc(MC_LI, vr);
			mc.pr1 = vr_state[vr].pr;
			mc.const_num = p->const_value;
			mc.ori_sem = "li";
			mcs.push_back(mc);
		}
		else
		{
			X64mc mc(MC_LD, vr);
			mc.pr1 = vr_state[vr].pr;
			mc.ori_sem = "memory ld";
			mc.ld_off = (method == O0) ? vr_off(vr) : declare_record.get_vr_off_O1(vr, scp);
			mcs.push_back(mc);

			// TODO ld is not dirty
//			vr_state[vr].dirty = 0;
		}
	}

	return vr_state[vr].pr;
}

int get_pr_alloc_imm(
    enum Optimize_level method,
    Scope *scp,
    vector<X64mc> &mcs,
    BasicBlock *bb, int mc_idx, int vr,
    int reserved_pr_mask)
{
	Ast *p = declare_record.ast[vr];
	if (p->sem_stamp == SEM_IMMEDIATE)
		return get_pr(method, scp, X64PR_MAX, mcs, bb, mc_idx, vr, VR_USAGE_READ, true, reserved_pr_mask);

	return get_pr(method, scp, X64PR_MAX, mcs, bb, mc_idx, vr, VR_USAGE_READ, false, reserved_pr_mask);
}

static int get_pr(BasicBlock *bb, int vr, int u, int reserved_pr_mask = 0, int expect = X64PR_MAX)
{
	return get_pr(O0, nullptr, expect, bb->mc_raO0, bb, -1, vr, u, false, reserved_pr_mask);
}
static int get_pr_alloc_imm(BasicBlock *bb, int vr, int reserved_pr_mask = 0)
{
	return get_pr_alloc_imm(O0, nullptr, bb->mc_raO0, bb, -1, vr, reserved_pr_mask);
}

static void ra_O0(Scope *scp)
{
	X64mc inst;

	BasicBlock *bb = scp->bb;
	vector<X64mc> &mcs = bb->mc_raO0;

	if (scp->sem_stamp == SEM_FUNC_DEFINE)
	{
		assert(scp->arg.size() <= 1);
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

	for (int i = 0; i < bb->mc_O0.size(); i++)
	{
		X64mc mc = bb->mc_O0[i];
		MachineCodeStamp mc_stamp = mc.stamp;

		switch (mc_stamp)
		{
		case MC_ASSIGN:
			//			if (mc.s1 == mc.s2)
//				break;
			mc.pr1 = get_pr(bb, mc.s1, VR_USAGE_READ);
			mc.pr_dst = get_pr(bb, mc.dst, VR_USAGE_WRITE);
			mcs.push_back(mc);
			spill_vr(mc, mcs);
			break;

		case MC_ADD:
			case MC_SUB:
			case MC_IMUL:

		case MC_CMP_E:
			case MC_CMP_NE:
			case MC_CMP_L:
			case MC_CMP_LE:
			case MC_CMP_G:
			case MC_CMP_GE:
			mc.pr1 = get_pr_alloc_imm(bb, mc.s1);
			mc.pr2 = get_pr(bb, mc.s2, VR_USAGE_READ);
			mc.pr_dst = get_pr(bb, mc.dst, VR_USAGE_WRITE);

			mcs.push_back(mc);
			spill_vr(mc, mcs);
			break;

		case MC_DIV:
			if (pr_state[EAX].vr != INVALID_VR)
				spill_vr(pr_state[EAX].vr, mcs);
			if (pr_state[EDX].vr != INVALID_VR)
				spill_vr(pr_state[EDX].vr, mcs);

			mc.pr1 = get_pr(bb, mc.s1, VR_USAGE_READ, (1 << EAX) | (1 << EDX));
			mc.pr2 = get_pr_alloc_imm(bb, mc.s2, (1 << EAX) | (1 << EDX));
			mc.pr_dst = get_pr(bb, mc.dst, VR_USAGE_WRITE, (1 << EAX) | (1 << EDX));

			mcs.push_back(mc);
			spill_vr(mc, mcs);
			break;

		case MC_TEST:
			mc.pr1 = get_pr_alloc_imm(bb, mc.s1);

			mcs.push_back(mc);
			spill_vr(mc, mcs);
			break;

		case MC_SAVE_RET:
			mc.pr1 = get_pr(bb, mc.s1, VR_USAGE_READ);
			mcs.push_back(mc);
			spill_vr(mc, mcs);
			break;

		case MC_victim:
		case MC_ra:
			default:
			ERR("%d \n", mc_stamp);
			break;
		}
	}

	for (Scope *p : scp->clds)
		ra_O0(p);
}

int align16(int &n)
{
	int align = 16;
	n = ((n / align) + (bool) (n % align)) * align;
	return n;

//	return (n + 15) & ~15;
}

//static void dump()
//{
//	printf("\n========== mc alloc ==========\n");
//	dump_mc(&file_scp);
//}

static int _asm_len = 0;
static void print_asm_sem(FILE *fp, X64mc &mc)
{
	fprintf(fp, "%*s#%s", (_asm_len < 48) ? (48 - _asm_len) : 2, "", mc.ori_sem.c_str());

	if (mc.dst >= 0)
		fprintf(fp, ", %s=%%%d", vr_name(mc.dst), mc.dst);
	if (mc.s1 >= 0)
		fprintf(fp, " %s=%%%d", vr_name(mc.s1), mc.s1);
	if (mc.s2 >= 0)
		fprintf(fp, " %s=%%%d", vr_name(mc.s2), mc.s2);

//	if (mc.dst >= 0)
//		fprintf(fp, ", %%%d", mc.dst);
//	if (mc.s1 >= 0)
//		fprintf(fp, " %%%d", mc.s1);
//	if (mc.s2 >= 0)
//		fprintf(fp, " %%%d", mc.s2);

	if (mc.start_cycle >= 0)
		fprintf(fp, ", cyc %d", mc.start_cycle);
	fprintf(fp, "\n");
}

#define PRINT_ASM_HEAD(fmt, ...) fprintf(fp, fmt "\n", ##__VA_ARGS__)
#define PRINT_ASM(fmt, ...) _asm_len = 8 + fprintf(fp, "\t" fmt , ##__VA_ARGS__)

static void collect_saved_pr(const Scope *scp, const string &asm_file, vector<int> &saved_pr)
{
	const vector<X64mc> &mcs = (asm_file == "a0.s") ? scp->bb->mc_raO0 : scp->bb->mc_raO1;

	for (int pr = 0; pr < X64PR_MAX; pr++)
	{
		if (!need_prologue_save_pr(mcs, pr))
			continue;

		if (std::find(saved_pr.begin(), saved_pr.end(), pr) == saved_pr.end())
			saved_pr.push_back(pr);
	}

	for (Scope *p : scp->clds)
		collect_saved_pr(p, asm_file, saved_pr);
}

static void dump_bb_asm(FILE *fp, Scope *scp, const string &asm_file, vector<int> &saved_pr)
{
//	LOG("scp: %s", scp->name.c_str());
	if (scp->sem_stamp == SEM_FUNC_DEFINE)
	{
		PRINT_ASM_HEAD(".intel_syntax noprefix");
		PRINT_ASM_HEAD(".globl %s \n", scp->name.c_str());
		PRINT_ASM_HEAD("%s:", scp->name.c_str());

		int rsp_off = (asm_file == "a1.s") ? declare_record.next_spill_off : declare_record.offset;
		align16(rsp_off);
		//	printf("vreg.offset %d, rsp_of %d\n", vreg.offset, rsp_of);

		PRINT_ASM("push rbp \n");
		PRINT_ASM("mov rbp, rsp \n");
		PRINT_ASM("sub rsp, %d \n\n", rsp_off);

		for (int pr : saved_pr)
		{
			PRINT_ASM("push %s \n", pr_name_64(pr));
		}
		if (saved_pr.size() % 2)
			PRINT_ASM("sub rsp, 8 \n");
	}
	//////////////////////////////////////////////////

	BasicBlock *bb = scp->bb;
	if ((
	    bb->is_entry_label
	        || bb->mc_raO0.size()
	        || bb->mc_raO1.size()
	    )
	    && scp->sem_stamp != SEM_FUNC_DEFINE
	        )
	{
		PRINT_ASM_HEAD("\n%s:", scp->name.c_str());
	}

	vector<X64mc> *mc_list;
	if (asm_file == "a0.s")
		mc_list = &bb->mc_raO0;
	else if (asm_file == "a1.s")
		mc_list = &bb->mc_raO1;
	else
		ERR("%s", asm_file.c_str());

//	if(scp->sem_stamp == SEM_FUNC_DEFINE)
//	{
//		assert(scp->arg.size() == 1);
//		int vr = scp->arg[0];
//	}

	for (X64mc &r : *mc_list)
	{
		X64mc mc = r;
		MachineCodeStamp stamp = mc.stamp;
		MachineCodeStamp mc_cmp;
		MachineCodeStamp mc_set;

		switch (stamp)
		{
		case MC_LI:
			PRINT_ASM("%s %s, %d", mc_info[stamp].code, pr_name_asm(mc.pr1, mc.s1), mc.const_num);
			print_asm_sem(fp, mc);
			break;

		case MC_LD:
			PRINT_ASM("%s %s, dword ptr [rbp - %d]", mc_info[stamp].code,
			    pr_name_asm(mc.pr1, mc.s1),
			    mc.ld_off);
			print_asm_sem(fp, mc);
			break;

		case MC_victim:
		case MC_ra:
			PRINT_ASM("");
			print_asm_sem(fp, mc);
			break;

		case MC_ST:
			PRINT_ASM("%s dword ptr [rbp - %d], %s ", mc_info[stamp].code,
			    mc.st_off,
			    pr_name_asm(mc.pr1, mc.s1));
			print_asm_sem(fp, mc);
			break;

		case MC_ASSIGN:
			if (mc.pr_dst != mc.pr1)
			{
				PRINT_ASM("%s %s, %s", mc_info[stamp].code, pr_name_asm(mc.pr_dst, mc.dst),
				    pr_name_asm(mc.pr1, mc.s1));
				print_asm_sem(fp, mc);
			}
			break;

		case MC_NEG:
			PRINT_ASM("%s %s", mc_info[stamp].code, pr_name_asm(mc.pr1, mc.s1));
			print_asm_sem(fp, mc);
			break;

		case MC_ADD:
			case MC_SUB:
			case MC_IMUL:
			if (mc.pr_dst != mc.pr1)
			{
				PRINT_ASM("mov %s, %s", pr_name_asm(mc.pr_dst, mc.dst), pr_name_asm(mc.pr1, mc.s1));
				print_asm_sem(fp, mc);
			}
			PRINT_ASM("%s %s, %s", mc_info[stamp].code,
			    pr_name_asm(mc.pr_dst, mc.dst),
			    pr_name_asm(mc.pr2, mc.s2));
			print_asm_sem(fp, mc);
			break;

		case MC_DIV:
			PRINT_ASM("mov eax, %s \n", pr_name_asm(mc.pr1, mc.s1));
			PRINT_ASM("cdq \n");
			PRINT_ASM("idiv %s \n", pr_name_asm(mc.pr2, mc.s2));
			if (mc.pr_dst != EAX)
				PRINT_ASM("mov %s, eax", pr_name_asm(mc.pr_dst, mc.dst));
			print_asm_sem(fp, mc);
			break;

		case MC_CMP_E:
			case MC_CMP_NE:
			case MC_CMP_L:
			case MC_CMP_LE:
			case MC_CMP_G:
			case MC_CMP_GE:

			mc_cmp = fake_cmp_mc_to_real_mc[stamp].mc_cmp;
			PRINT_ASM("%s %s, %s", mc_info[mc_cmp].code,
			    pr_name_asm(mc.pr1, mc.s1),
			    pr_name_asm(mc.pr2, mc.s2));
			print_asm_sem(fp, mc);

			if (mc.pr_dst != X64PR_MAX)
			{
				mc_set = fake_cmp_mc_to_real_mc[stamp].mc_set;
				PRINT_ASM("%s %s", mc_info[mc_set].code, pr_name_byte(mc.pr_dst));
				print_asm_sem(fp, mc);

				PRINT_ASM("movzx %s, %s", pr_name(mc.pr_dst), pr_name_byte(mc.pr_dst));
				print_asm_sem(fp, mc);
			}
			break;

		case MC_TEST:
			PRINT_ASM("%s %s, %s", mc_info[stamp].code,
			    pr_name_asm(mc.pr1, mc.s1),
			    pr_name_asm(mc.pr1, mc.s1));
			print_asm_sem(fp, mc);

			break;

		case MC_SAVE_RET:
			//			PRINT_ASM("#---------------- print ret ----------------# \n");
//			PRINT_ASM("mov esi, %s \n", pr_name_asm(mc.pr1, mc.s1));
//			PRINT_ASM("lea rdi, [rip + fmt] \n");
//			PRINT_ASM("mov eax, 0 \n");
//			PRINT_ASM("call printf@PLT \n");
//			PRINT_ASM("#------------------------------------------# \n");

			PRINT_ASM("mov eax, %s \n", pr_name_asm(mc.pr1, mc.s1));
			break;

		default:
			ERR("%d", stamp);
			break;
		}
	}

	if (scp->jmp_out != 0)
	{
		PRINT_ASM("%s %s \n", mc_info[bb->jmp_mc_stamp].code,
		    scp->jmp_out->name.c_str());
	}

	for (Scope *p : scp->clds)
		dump_bb_asm(fp, p, asm_file, saved_pr);

	//////////////////////////////////////////////////

	if (scp->sem_stamp == SEM_FUNC_DEFINE)
	{
		PRINT_ASM_HEAD("\n\n.L_return:");
		if (saved_pr.size() % 2)
			PRINT_ASM("add rsp, 8 \n");
		for (int i = (int) saved_pr.size() - 1; i >= 0; i--)
		{
			PRINT_ASM("pop %s \n", pr_name_64(saved_pr[i]));
		}
		PRINT_ASM("mov rsp, rbp \n");
		PRINT_ASM("pop rbp \n");
		PRINT_ASM("ret \n\n");
		PRINT_ASM_HEAD(".section .note.GNU-stack,\"\",@progbits");
	}
}
void dump_asm(const string &asm_file)
{
	FILE *fp = fopen(asm_file.c_str(), "w");
	assert(fp);
	// string s = "#========== " + asm_file + " ==========#";

	// PRINT_ASM_HEAD("%s", s.c_str());
//PRINT_ASM_HEAD(".intel_syntax noprefix");
//	PRINT_ASM_HEAD(".extern printf");
//
//	PRINT_ASM_HEAD(".section .rodata");
//	PRINT_ASM_HEAD("fmt:");
//	PRINT_ASM(".string \"Result: %%d\\n\" \n");
//
//	PRINT_ASM_HEAD(".section .text");

	vector<int> saved_pr;
	collect_saved_pr(&file_scp, asm_file, saved_pr);

	dump_bb_asm(fp, &file_scp, asm_file, saved_pr);
	fclose(fp);
}
#undef PRINT_ASM_HEAD
#undef PRINT_ASM

void reg_alloc_O0()
{
	vr_state.clear();
	vr_state.resize(vr_size);

	ra_O0(&file_scp);
}