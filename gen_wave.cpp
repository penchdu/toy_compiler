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

vector<Wave> bb_vr_wave;

void init_wave(BasicBlock *bb)
{
	for (auto &r : bb_vr_wave)
	{
		r.score.clear();
		r.score.shrink_to_fit();
		r.appear_cnt.clear();
		r.appear_cnt.shrink_to_fit();
	}

	for (auto &mc : bb->mc_schedu)
	{
		if(mc.dst >= 0)
			bb->vr_unique.push_back(mc.dst);
		if(mc.s1 >= 0)
			bb->vr_unique.push_back(mc.s1);
		if(mc.s2 >= 0)
			bb->vr_unique.push_back(mc.s2);
	}
	auto &v = bb->vr_unique;
	std::sort(v.begin(), v.end());
	v.erase(std::unique(v.begin(), v.end()), v.end());

	int mc_list_size = bb->mc_schedu.size();

	for (int vr : bb->vr_unique)
	{
		bb_vr_wave[vr].mc_list_size = mc_list_size;
		bb_vr_wave[vr].score.resize(mc_list_size, 0);
		bb_vr_wave[vr].appear_cnt.resize(mc_list_size, 0);
	}

	for (int mc_idx = 0; mc_idx < mc_list_size; mc_idx++)
	{
		X64mc &mc = bb->mc_schedu[mc_idx];
		for (int i = 0; i < 3; i++)
		{
			int vr = mc.vr_list[i];
			if (vr >= 0)
				bb_vr_wave[vr].appear_cnt[mc_idx]++;
		}

		int dst = mc.vr_list[0];
		if(dst >= 0)
		{

		}

	}
}
void dump_wave(BasicBlock *bb)
{
	static const char *level[] = {
	    " ",
	    "▁",
	    "▂",
	    "▃",
	    "▄",
	    "▅",
	    "▆",
	    "▇",
	    "█",
	};
	printf("\n========== wave ==========\n");

	for (int vr : bb->vr_unique)
	{
		const vector<float> &score = bb_vr_wave[vr].score;
		if (score.empty())
			continue;

		float max_score =
		    *std::max_element(score.begin(), score.end());

		printf("VR %-4d | ", vr);

		if (max_score <= 0.0f)
		{
			for (size_t pc = 0; pc < score.size(); ++pc)
				printf(" ");
			printf("\n");
			continue;
		}

		for (float s : score)
		{
			float ratio = s / max_score;
			int h = (int) (ratio * 8.0f);
			if (h < 0)
				h = 0;
			if (h > 8)
				h = 8;
			printf("%s", level[h]);
		}
		printf("  max=%.2f\n", max_score);
	}
	printf("     ");

	if (!bb->vr_unique.empty())
	{
		int n = bb_vr_wave[bb->vr_unique[0]].score.size();
		printf("   ");
		for (int i = 0; i < n; ++i)
		{
			if (i % 10 == 0)
				printf("|");
			else
				printf("-");
		}
		printf("\n     ");
		for (int i = 0; i < n; ++i)
		{
			if (i % 10 == 0)
				printf("%-10d", i);
		}
		printf("\n");
	}
	printf("===========================\n");
}
#include <cstdio>
#include <cstdlib>

void dump_wave_gnuplot(Wave &wave, int vr)
{
	char data_file[128];
	sprintf(data_file, "./tmp/vr_wave_%d.dat", vr);
	FILE *fp = fopen(data_file, "w");
	assert(fp);

	for (int pc = 0; pc < wave.score.size(); pc++)
		fprintf(fp, "%d %.6f\n", pc, wave.score[pc]);
	fclose(fp);

	FILE *gp = popen("gnuplot -persist", "w");
	assert(gp);
	fprintf(gp, "set title 'VR %d wave'\n"
		"set xlabel 'PC'\n"
		"set ylabel 'Score'\n"
		"set grid\n"
		"plot '%s' using 1:2 with lines lw 2 title 'score'\n",
	    vr, data_file);

	pclose(gp);
}
static void dump_all_wave_gnuplot(BasicBlock *bb)
{
	FILE *fp = fopen("/tmp/all_wave.dat", "w");
	int count = 0;

	for (int vr : bb->vr_unique)
	{
		printf("dump VR %d size=%ld\n",
		    vr,
		    bb_vr_wave[vr].score.size());

		for (int pc = 0; pc < bb_vr_wave[vr].score.size(); pc++)
		{
			fprintf(fp, "%d %d %.6f\n",
			    pc, vr, bb_vr_wave[vr].score[pc]);

			count++;
		}
	}
	fclose(fp);
	printf("dump points=%d\n", count);
}

static void compute_wave_triangle(Wave &w)
{
	constexpr int R = 5;
	const int n = w.appear_cnt.size();
	std::fill(w.score.begin(), w.score.end(), 0.0f);

	for (int use_pc = 0; use_pc < n; ++use_pc)
	{
		if (w.appear_cnt[use_pc] == 0)
			continue;

		for (int pc = 0; pc < n; ++pc)
		{
			int d = std::abs(pc - use_pc);
			if (d <= R)
			{
				float weight = (float) (R - d) / R;
				w.score[pc] += w.appear_cnt[use_pc] * weight;
			}
		}
	}
}
static void compute_wave_decay(Wave &_wave)
{
	int left_radius = 4;
	float decay = 0.8f;
	const int inst_size = _wave.appear_cnt.size();
	std::fill(_wave.score.begin(), _wave.score.end(), 0.0f);

	for (int inst_idx = 0; inst_idx < inst_size; inst_idx++)
	{
		int count = _wave.appear_cnt[inst_idx];
		if (count == 0)
			continue;

		for (int prev__after_use_idx = 0; prev__after_use_idx < inst_size; prev__after_use_idx++)
		{
//            if (_wave.insts[prev__after_use_idx] == 0)
//                continue;
			float weight = 0.0f;

			if (prev__after_use_idx <= inst_idx)
			{
				int distance = inst_idx - prev__after_use_idx;

				if (distance <= left_radius)
					weight = (float) (left_radius - distance) / left_radius;
			}
			else
			{
				int d = prev__after_use_idx - inst_idx;
				weight = std::exp(-decay * d);
			}

			_wave.score[prev__after_use_idx] += count * weight;
		}
	}
}
static void gen_wave_decay_gemini_improved(Wave &vr_wave)
{
	std::fill(vr_wave.score.begin(), vr_wave.score.end(), 0.0f);

	constexpr int left_radius = 3;
	constexpr float decay = 0.35f;

	for (int mc_idx = 0; mc_idx < vr_wave.mc_list_size; mc_idx++)
	{
		int count = vr_wave.appear_cnt[mc_idx];
		if (count == 0)
			continue;

		for (int pc = 0; pc < vr_wave.mc_list_size; pc++)
		{
			float weight = 0.0f;

			if (pc < mc_idx)
			{
				// 【use 前 ( Look-ahead )】：采用平滑的二次方或高斯上升，让临近 use 时迅速拉升
				int distance = mc_idx - pc;
				if (distance <= left_radius)
				{
					float ratio = (float) distance / left_radius;
					weight = 1.0f - ratio * ratio; // 二次方衰减，比线性更平滑，临近时上升更快
				}
			}
			else if (pc == mc_idx)
			{
				// 【use 当天】：满分 1.0
				weight = 1.0f;
			}
			else
			{
				// 【use 后】：指数衰减
				int d = pc - mc_idx;
				weight = std::exp(-decay * d);
			}

			// 核心：利用 count 和权重累加！
			// 连续使用时，多个 use 点的 weight 会在此处进行叠加 (Superposition)
			vr_wave.score[pc] += (float) count * weight;
		}
	}
}
void gen_wave(BasicBlock *bb)
{
	/*
	 *                  ┌─ local wave
VR uses ─────────┼─ density
                 ├─ consecutive-run
                 ├─ short/medium/long horizon
                 └─ loop / future pressure
                          ↓
                    final score
                          ↓
                    victim select
	 *
	 */
	for (int vr : bb->vr_unique)
	{
//    	compute_wave_triangle(wave[vr]);
//		compute_wave_decay(vrwave[vr]);
		gen_wave_decay_gemini_improved(bb_vr_wave[vr]);
//		dump_wave_gnuplot(vrwave[13], 13);
	}
}

