// loop=8500000
int test(int n)
{
	int w0 = n + 1;
	int w1 = n + 2;
	int w2 = n + 3;
	int w3 = n + 4;
	int w4 = n + 5;
	int w5 = n + 6;
	int w6 = n + 7;
	int w7 = n + 8;
	int x0 = n + 9;
	int x1 = n + 10;
	int x2 = n + 11;
	int x3 = n + 12;
	int x4 = n + 13;
	int x5 = n + 14;
	int x6 = n + 15;
	int x7 = n + 16;
	int y = n + 17;

	y = w0 * x0 + w1 * x1 + w2 * x2 + w3 * x3;
	y = y + w4 * x4 + w5 * x5 + w6 * x6 + w7 * x7;

	return y;
}