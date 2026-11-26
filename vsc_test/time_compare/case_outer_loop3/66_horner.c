// loop=11000000
int test(int n)
{
	int x = n + 1;
	int a0 = n + 2;
	int a1 = n + 3;
	int a2 = n + 4;
	int a3 = n + 5;
	int a4 = n + 6;
	int a5 = n + 7;
	int a6 = n + 8;
	int a7 = n + 9;
	int p = n + 10;

	p = a7;
	p = p * x + a6;
	p = p * x + a5;
	p = p * x + a4;
	p = p * x + a3;
	p = p * x + a2;
	p = p * x + a1;
	p = p * x + a0;

	return p;
}