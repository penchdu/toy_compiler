#!/bin/bash
# clang18_env.sh — clang18 variant shared pass-switch env vars + compile flags
# sourced by asm_compare.sh / gen_all_asm.sh / gen_all_asm_case2.sh etc.
# values: 0=disable, 1=enable, 2=illegal (triggers error to detect if the pass fires)
# goal: forbid algebraic simplification and CSE, disable complex passes like loop vectorize/inline

# ============================================================
# compiler and compile options (clang18-specific only)
# ============================================================
# only contains the trimmed clang18 compiler path and compile flags.
# gcc / system clang-20 etc. (unrelated to clang18) are defined locally by each using script.
# ============================================================
CLANG_CC=/home/x/clang-20.1.8/build/bin/clang
CLANG_OPT=-O2
CLANG_ASM_FLAGS_PRE="-masm=intel -mno-red-zone -fno-asynchronous-unwind-tables"
CLANG_ASM_FLAGS_POST="-fno-PIC -fno-vectorize -fno-slp-vectorize -fno-omit-frame-pointer"
CLANG_SLOW_INCDEC="-Xclang -target-feature -Xclang +slow-incdec"
CLANG_VERBOSE_ASM="-fverbose-asm"
CLANG_FLAGS="$CLANG_OPT $CLANG_ASM_FLAGS_PRE $CLANG_ASM_FLAGS_POST $CLANG_SLOW_INCDEC $CLANG_VERBOSE_ASM"

default_env_val=1
always_enable=1

always_disable=0
# ============================================================
# 1. algebraic simplification & value numbering (core: algebraic simplify + CSE)
# ============================================================
export clang18_RegisterCoalescer=${always_enable}    			# register coalescing (remove copy instrs, merge liveness)
export clang18_MachineCopyPropagation=${always_enable}			# machine code copy propagation
export clang18_PostRAMachineCopyPropagation=${always_enable}  	# post-RA machine copy propagation
export clang18_PeepholeOptimizer=${always_enable}    			# peephole optimization
export clang18_PeepholeEPCallbacks=${always_enable}  			# backend expand peephole callbacks (SelectionDAG level)

export clang18_GlobalDCE=${always_enable}            		# global dead code elimination
export clang18_ADCE=${always_enable}                 		# aggressive dead code elimination, removes junk after simplification
export clang18_BDCE=${always_enable}                 		# bit-tracking dead code elimination, useful for shift/bitwise simplify

export clang18_Reassociate=${always_disable}     	# reassociate add/mul chains, pairs with CSE
export clang18_GVN=${always_disable}                 # global value numbering, common subexpression elimination (CSE)
export clang18_EarlyCSE=${always_disable}            # early CSE, removes simple redundant computation
export clang18_SDAGCSE=${always_disable}             # selection DAG CSE
export clang18_MachineCSE=${always_disable}          # machine CSE (common subexpression elimination)

export clang18_DAGCombine=${always_disable}			# DAG combine
export clang18_InstCombine=${always_disable}			# instruction/algebraic simplify: const folding / strength reduction / algebraic identities
export clang18_AggressiveInstCombine=${always_disable}		# aggressive instruction combine: cross-instruction pattern folding (popcount/saturating arith/truncation/bitwise combos)
export clang18_X86FixupLEAs=${always_disable}       	# LEA fixup
export clang18_X86OptimizeLEAs=${always_disable}     # LEA optimization (affects add instruction count)

export clang18_InstSimplify=${always_disable}		# instruction-level simple simplify (const folding etc. lightweight ops)
export clang18_MachineCombiner=${always_disable}    	# machine instruction reassociation (changes expression tree)
export clang18_IPSCCP=${always_disable}              # interprocedural SCCP
export clang18_IndVarSimplify=${always_disable}      # induction variable simplify (e.g. i*4 becomes +4 each time)

export clang18_ConstantMerge=${always_disable}		# constant merge
export clang18_GlobalOpt=${always_disable}			# global variable optimization
export clang18_SCCP=${always_disable}       			# sparse conditional constant propagation, turns runtime constants into compile-time constants
# ============================================================
# 2. control-flow simplification
# ============================================================
export clang18_SimplifyCFG=${always_disable}          		# simplify control flow / merge branches, exposes more equality and constant relations
export clang18_LibCallsShrinkWrap=${default_env_val}   		# library call shrink wrapping
export clang18_LowerConstantIntrinsics=${always_disable}  	# lower constant intrinsics
# ============================================================
# 3. loop optimizations
# ============================================================
export clang18_LoopRotate=${default_env_val}           # loop rotate
export clang18_LoopSimplifyCFG=${always_disable}      # loop CFG simplify
export clang18_LoopInstSimplify=${always_disable}     # loop instruction simplify
export clang18_SimpleLoopUnswitch=${default_env_val}   # simple loop unswitch
export clang18_LoopFlatten=${default_env_val}          # loop flatten
export clang18_LoopIdiomRecognize=${default_env_val}   # loop idiom recognize (memset etc.)
export clang18_LoopDeletion=${default_env_val}         # dead loop deletion
export clang18_LoopDistribute=${default_env_val}       # loop distribute
export clang18_LoopInterchange=${default_env_val}      # loop interchange
export clang18_LoopSink=${default_env_val}             # loop sink
export clang18_LoopVectorize=${default_env_val}        # loop vectorize (disabled)
export clang18_LoopLoadElim=${default_env_val}         # loop load elimination
export clang18_LICM=${always_enable}                 # loop invariant code motion
export clang18_EarlyMachineLICM=${default_env_val}     # early machine LICM
export clang18_MachineLICM=${default_env_val}          # machine LICM
# ============================================================
# 4. memory optimizations
# ============================================================
export clang18_SROA=${default_env_val}                 # scalar replacement of aggregates
export clang18_MemCpyOpt=${default_env_val}            # memcpy optimization
export clang18_Float2Int=${default_env_val}            # convert float ops to int (when equivalent)
# ============================================================
# 5. inlining & interprocedural optimizations
# ============================================================
export clang18_AlwaysInliner=${always_disable}        	# always inline
export clang18_Inliner=${default_env_val}              	# inline
export clang18_DeadArgElim=${default_env_val}          	# dead argument elimination
export clang18_TailCallElim=${default_env_val}         	# tail call elimination
export clang18_CalledValuePropagation=${default_env_val}  # called value propagation
export clang18_OpenMPOpt=${default_env_val}            	# OpenMP optimization
export clang18_Attributor=${default_env_val}           	# attribute deduction
# ============================================================
# 6. vectorization & special optimizations
# ============================================================
export clang18_VectorCombine=${default_env_val}        # vector combine
export clang18_SLPVectorizer=${default_env_val}        # SLP vectorize
export clang18_DivRemPairs=${default_env_val}          # div/rem pair optimization
export clang18_CoroElide=${default_env_val}            # coroutine elide
# ============================================================
# 7. backend machine-level optimizations
# ============================================================
export clang18_PreRAScheduler=${always_enable}       		# pre-RA instruction scheduling
export clang18_PostRAScheduler=${always_enable}      		# post-RA scheduling
export clang18_EarlyIfConverter=${default_env_val}     		# early if-conversion (branch to cmov)

export clang18_X86CmovConverter=${default_env_val}     		# cmov conversion (conditional move generation)
export clang18_StackSlotColoring=${always_enable}    		# stack slot coloring
export clang18_MachineLateInstrsCleanup=${always_enable}  	# late machine instruction cleanup
export clang18_BlockPlacement=${default_env_val}       		# block placement optimization
export clang18_MachineOutliner=${default_env_val}      		# machine outliner
export clang18_DetectDeadLanes=${default_env_val}      		# dead lane detection
export clang18_InitUndef=${default_env_val}            		# undefined initialization
export clang18_ProcessImplicitDefs=${default_env_val}  		# implicit defs processing
export clang18_RenameIndependentSubregs=${default_env_val}  	# rename independent subregisters
export clang18_PostRewrite=${always_enable}          		# post-rewrite optimization
export clang18_BranchFolder=${default_env_val}         		# branch folding
export clang18_TailDuplicate=${default_env_val}        		# tail duplication
# --- added: high/medium-impact passes (enabled by default, disable to compare) ---
export clang18_LiveRangeShrink=${always_enable}      		# live range shrink (directly affects register pressure)
export clang18_X86DomainReassignment=${default_env_val} 		# execution domain reassignment (int/SSE)
export clang18_EarlyTailDuplicate=${always_enable}   		# pre-RA tail block duplication
export clang18_OptimizePHIs=${always_enable}         		# PHI node optimization
export clang18_X86FixupSetCC=${always_enable}        		# setcc fixup
export clang18_X86CallFrameOptimization=${always_enable}  	# call frame optimization
export clang18_X86AvoidStoreForwardingBlocks=${always_enable}  # avoid store-to-load forwarding stalls
export clang18_X86FlagsCopyLowering=${default_env_val} 		# EFLAGS copy lowering
export clang18_MachineSinking=${default_env_val}       		# machine sinking
export clang18_PostRAMachineSinking=${default_env_val}  		# post-RA machine sinking
export clang18_ImplicitNullChecks=${default_env_val}   		# implicit null checks
export clang18_ShrinkWrap=${default_env_val}           		# shrink wrap (stack frame)
export clang18_BreakFalseDeps=${default_env_val}       		# break false dependencies
# ============================================================
# 8. X86 backend-specific optimizations
# ============================================================
export clang18_X86ExecutionDomainFix=${default_env_val}  # execution domain fix
export clang18_X86FixupBWInsts=${default_env_val}       # byte/word instruction fixup
export clang18_X86PadShortFunctions=${default_env_val}  # short function padding
export clang18_X86FixupInstTuning=${default_env_val}    # instruction tuning fixup
export clang18_X86DiscriminateMemOps=${default_env_val} # memory ops discrimination
export clang18_X86SpeculativeExecutionSideEffectSuppression=${default_env_val}  # speculative execution side-effect suppression