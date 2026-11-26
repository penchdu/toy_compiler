/*
 * a.cpp
 *
 *  Created on: 2026年9月5日
 *      Author: x
 */

#include "frontend.h"
#include "x64_back_end.h"
#include <chrono>

VrDeclareRecord declare_record;

static void time_mark(const char *name)
{
	static double t_last = 0;
	auto now = std::chrono::steady_clock::now();
	double t = std::chrono::duration<double>(now.time_since_epoch()).count();
	if (t_last == 0)
		printf("[time] %-24s\n", name);
	else
		printf("[time] %-24s +%.3fs\n", name, t - t_last);
	t_last = t;
}

int main(int argc, char **argv)
{
	const char *file = 0;
	if (argc == 1)
		file = "./test/1.c";
	else
		file = argv[1];

	FILE *fp = fopen(file, "r");
	assert(fp);
	setbuf((FILE *)stdout, 0);

	time_mark("start");
	lexer(fp);
	time_mark("lexer");

	parser();
	time_mark("parser");

	sem_analysis();
	time_mark("sem_analysis");

	three_addr_code_O0();
	time_mark("three_addr_code_O0");

	machine_code_O0();
	time_mark("machine_code_O0");

	reg_alloc_O0();		// create a.s in current location
	time_mark("reg_alloc_O0");
	if (argc == 1)
		dump_asm("a0.s");
	time_mark("dump a0.s");

	three_addr_code_O1();
	time_mark("three_addr_code_O1");

	machine_code_O1();
	time_mark("machine_code_O1");

	schedule();
	time_mark("schedule");

	reg_alloc_O1();
	time_mark("reg_alloc_O1");

	if (argc == 1)
	{
		system("gcc  print_test.c  a0.s  -o  a0  -O0");
		system("gcc  print_test.c  a1.s  -o  a1  -O0");
		system("./a0");
		system("./a1");

		system("gcc  -S  ./test/1.c  -o  print_test.s");
		system("gcc  print_test.c  print_test.s  -o  print_test");
		system("./print_test");
	}

	fclose(fp);
	return 0;
}