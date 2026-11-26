/*
 * mc_x86_64.h
 *
 *  Created on: 2026年9月11日
 *      Author: x
 */

#ifndef X64_BACK_END_H_
#define X64_BACK_END_H_

#include "enums.h"
#include "frontend.h"

/*
 *
 st[n] = dword ptr [n]

 push rbp
 mov rbp, rsp
 sub rsp, N


 li
 sem_const_num,
 load %s1, st[s1]
 mov %dst, <num>

 load,
 mov %dst, st[dst]

 store,
 mov st[dst], %dst

 op_assign,
 %dst = %s1
 mov %dst, %s1

 op_+-*,
 %dst = %s1 + %s2
 mov %dst, %s1
 add %dst, %s2

 op_+-*,
 %dst = %s1 + %s2	mov %dst, st[s1]
 add %dst, st[s2]

 op_div,
 %dst = %s1 / %s2
 mov %dst, %s1
 mov eax, %dst
 cdq
 idiv %s2
 mov %dst, eax

 sem_return
 mov eax, %dst
 mov rsp, rbp
 pop rbp
 ret
 */

enum X64PhysicReg {
	EAX,
	ECX,
	EDX,
	EBX,
	ESI,
	EDI,
	R8D,
	R9D,
	R10D,
	R11D,
	R12D,
	R13D,
	R14D,
	R15D,
	X64PR_MAX,

	PR_IMM,
};

bool is_callee_saved_pr(int pr);

struct VrState
{
	int pr = X64PR_MAX;
	int u = VR_USAGE_INVALID;
	bool dirty = 0;
	int expected_usage = VR_USAGE_INVALID;
	int score = 0;
};
extern vector<VrState> vr_state;

constexpr int INVALID_VR = -1;
struct PrState
{
	int vr = INVALID_VR;
//	int u = VR_USEAGE_INVALID;
};
extern vector<PrState> pr_state;

struct McDepend {
	vector<int> edges;
};

enum MachineCodeStamp {
	MC_LI,	// reg-num

	MC_ra,
	MC_victim,

	MC_LD,	// reg <- ptr
	MC_ST,	// reg -> ptr

	MC_ASSIGN,	// reg-reg
	MC_NEG,	// reg
	MC_ADD,	// reg-reg
	MC_SUB,
	MC_IMUL,
	MC_DIV,

//	MC_LOGIC_AND,
//	MC_LOGIC_OR,

	MC_CMP,	// setl cl

	MC_CMP_E,
	MC_CMP_NE,
	MC_CMP_L,
	MC_CMP_LE,
	MC_CMP_G,
	MC_CMP_GE,
	MC_TEST,

	MC_SET_E,
	MC_SET_NE,
	MC_SET_L,
	MC_SET_LE,
	MC_SET_G,
	MC_SET_GE,
	MC_SET_TEST,

	MC_JMP,
	MC_JE,
	MC_JNE,
	MC_JL,
	MC_JLE,
	MC_JG,
	MC_JGE,

	MC_SAVE_RET,	// reg-reg
	MC_INVALID,
};
struct CmpToCmp {
	MachineCodeStamp mc_cmp;
	MachineCodeStamp mc_set;
};

struct McInfo {
	int latency = -1;
	const char *code;	// just for print
};
extern const McInfo mc_info[];
extern VrDeclareRecord declare_record;

enum McStatue{
	NOT_READY,
	READY,
	RUNNING,
	FINISHED,
};

typedef double F64;
//typedef float F64;

struct ScheduleScore {
	int mc_idx = -1;
	int latency = 0;
	bool can_emit = 0;
	int pr_increase = 0;
//	int left_use = -1;
	F64 score = 0;
};

static int mcidx = 0;
struct X64mc {
	X64mc(MachineCodeStamp mc_stamp, int tac_dst, int tac_s1, int tac_s2)
	{
		stamp = mc_stamp;
		dst = tac_dst;
		s1 = tac_s1;
		s2 = tac_s2;

		idx = mcidx++;
	}
	X64mc(MachineCodeStamp mc_stamp, int tac_dst, int tac_s1)
	{
		stamp = mc_stamp;
		dst = tac_dst;
		s1 = tac_s1;

		idx = mcidx++;
	}
	X64mc(MachineCodeStamp mc_stamp, int tac_s1)
	{
		stamp = mc_stamp;
		s1 = tac_s1;

		idx = mcidx++;
	}
	X64mc(MachineCodeStamp mc_stamp)
	{
		stamp = mc_stamp;
		idx = mcidx++;
	}
	X64mc()
	{
		stamp = MC_INVALID;
	}

	MachineCodeStamp stamp = MC_INVALID;

	union {
		struct {
			int dst = INVALID_VR;
			int s1 = INVALID_VR;
			int s2 = INVALID_VR;
		};
		int vr_list[3];
	};

	int ld_off = -1;
	int st_off = -1;
//	VrUsage s1_usage;
//	VrUsage s2_usage;

	// alloced for vr
	int pr_dst = X64PR_MAX;
	int pr1 = X64PR_MAX;	//todo rename
	int pr2 = X64PR_MAX;

	int const_num = 0;

	// put these here to easy dump
	string ori_sem;
	int chain_latency = -1;
	int start_cycle = -1;
	int idx = -1;
	int status = NOT_READY;
};

struct BasicBlock {
	Scope *scp = nullptr;
	bool is_entry_label = 0;
	vector<Tac> tac_O0;
	vector<X64mc> mc_O0;
	vector<X64mc> mc_raO0;

	vector<Tac> tac_O1;
	vector<X64mc> mc_O1;
	vector<X64mc> mc_schd;
	vector<X64mc> mc_raO1;
	vector<int> vr_unique;

//	Scope *exit_jmp = 0;
//	Scope *jmp_to = 0;
	MachineCodeStamp jmp_mc_stamp = MC_INVALID;
//	float max_wave_value = 0;
};

struct Wave {
	int vr;
	int mc_list_size;		// == score.size() == appear_cnt.size()
	vector<float> score;
	vector<int> appear_cnt;		// one vr use cnt in a mc, 0 ~ 3,  3->"a = a + a"; 2->"b = a + a"
	int dirty;
};
extern vector<Wave> bb_vr_wave;

void dump_mc(Scope *scp, string mc_list_name);
void gen_wave(BasicBlock *bb);
void dump_wave(BasicBlock *bb);
void dump_wave_gnuplot(Wave &w, int vr);
//void dump_asm();

//void spill_pr(vector<X64mc> &x64mc_alloced, int vr);
//void spill_pr(vector<X64mc> &x64mc_alloced, int vr1, int vr2);

void machine_code_O0();
void machine_code_O1();
void print_mc_err(const char *prefix, Scope *scp, const X64mc &mc, int idx);

void gen_use_def_chain(vector<X64mc> &x64mc, Scope *scp);
void dump_chain(vector<X64mc> &x64mc);
void gen_schd_chain_latency(vector<X64mc> &x64mc);

bool is_private_symb(Scope *scp, int vr);
bool need_prologue_save_pr(const vector<X64mc> &mcs, int pr);
void update_vr_consume_cnt(Scope *scp, int vr, int update_value = 1);
void reset_scope_symb_consume_cnt(Scope *scp, int value);
void clear_all_vr_consume_cnt(Scope *scp);
void check_vr_consume_cnt(Scope *scp);
bool has_function_unit(MachineCodeStamp stamp);
bool get_function_unit(MachineCodeStamp stamp);
int reamin_use_cnt(Scope *scp, const X64mc &mc, int vr);
void release_dead_vr(Scope *scp, X64mc &mc, int mc_idx);

F64 get_schedu_score(Scope *scp, vector<X64mc> &mcO1, int idx);
int mc_select2(Scope *scp, vector<X64mc> &mcO1);
void init_select2();
void mc_schd_backward(Scope *scp);
void schedule();

const char* pr_name(int pr);
const char* pr_name_64(int pr);
const char* pr_name_byte(int pr);
const char* pr_name_asm(int pr, int vr);

void spill_vr(
    enum Optimize_level method,
    Scope *scp,
    vector<VrState> &vr_to_pr,
    vector<PrState> &pr_to_vr,
    int vr, vector<X64mc> &mcs,
    const string &tag = "");

int get_pr_max_next_use(BasicBlock *bb, int mc_idx, int expect_pr = X64PR_MAX, int reserved_pr_mask = 0);
int get_pr(enum Optimize_level method,
    Scope *scp,
	int expect,
    vector<X64mc> &mcs, BasicBlock *bb, int mc_idx,
    int vr, int u,
    bool alloc_immediate = false,
    int reserved_pr_mask = 0);

int get_pr_alloc_imm(enum Optimize_level method, Scope *scp, vector<X64mc> &mcs, BasicBlock *bb, int mc_idx, int vr, int reserved_pr_mask = 0);

void dump_asm(const string &asm_file);
void reg_alloc_O0();
void reg_alloc_O1();

void dump_vr_state(const vector<VrState> &vp, const string &tag);
void check_pr_vr_consistency();
int check_dead_vr(Scope *scp, vector<X64mc> &mcs, int vr);
void init_wave(BasicBlock *bb);

int get_free_pr_num(const vector<PrState> &prst, int reserved_pr = X64PR_MAX);
void ra_O1__mc(Scope *scp, BasicBlock *bb, const X64mc &schedued, int i);

void ra_O1_regular_scope(Scope *scp);
void ra_O1(Scope *scp);

void while__pre_work(Scope *scp);
void while__end_work(Scope *scp);
int get_swap_pr(BasicBlock *bb);
void recover_pr_state(
    const vector<VrState> &before_vr2pr,
    const vector<PrState> &before_pr2vr,
    int swap_pr,
    vector<VrState> &now_vr2pr,
    vector<PrState> &now_pr2vr,
    Scope *scp_to_gen_mc);

void ra_O1_while(Scope *scp);
void ra_O1_continue_break_save_vr_state(Scope *scp);
//void ra_wave__continue(Scope *while_scp);
void ra_O1_if(Scope *if_scp);

#endif /* X64_BACK_END_H_ */