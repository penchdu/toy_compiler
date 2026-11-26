// loop=12000000
int test(int n)
{
	int a00 = n + 1;
	int a01 = n + 2;
	int a10 = n + 3;
	int a11 = n + 4;
	int x0 = n + 5;
	int x1 = n + 6;
	int t0 = n + 7;
	int t1 = n + 8;
	int y0 = n + 9;
	int y1 = n + 10;

	t0 = a00 * x0 + a01 * x1;
	t1 = a10 * x0 + a11 * x1;
	y0 = a00 * t0 + a10 * t1;
	y1 = a01 * t0 + a11 * t1;

	return y0 + y1;
}