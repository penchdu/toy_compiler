// loop=6000000
int test(int n)
{
	int a0 = n + 1;
	int a1 = n + 2;
	int a2 = n + 3;
	int a3 = n + 4;
	int a4 = n + 5;
	int a5 = n + 6;
	int a6 = n + 7;
	int a7 = n + 8;
	int b0 = n + 9;
	int b1 = n + 10;
	int b2 = n + 11;
	int b3 = n + 12;
	int b4 = n + 13;
	int b5 = n + 14;

	b0 = (a0 + a1 + a2) / 3;
	b1 = (a1 + a2 + a3) / 3;
	b2 = (a2 + a3 + a4) / 3;
	b3 = (a3 + a4 + a5) / 3;
	b4 = (a4 + a5 + a6) / 3;
	b5 = (a5 + a6 + a7) / 3;

	return b0 + b1 + b2 + b3 + b4 + b5;
}