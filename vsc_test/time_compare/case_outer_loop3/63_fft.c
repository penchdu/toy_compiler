// loop=9500000
int test(int n)
{
	int a0 = n + 1;
	int b0 = n + 2;
	int w0 = n + 3;
	int a1 = n + 4;
	int b1 = n + 5;
	int w1 = n + 6;
	int a2 = n + 7;
	int b2 = n + 8;
	int w2 = n + 9;
	int a3 = n + 10;
	int b3 = n + 11;
	int w3 = n + 12;
	int t0 = n + 13;
	int t1 = n + 14;
	int t2 = n + 15;
	int t3 = n + 16;

	t0 = w0 * b0;
	b0 = a0 - t0;
	a0 = a0 + t0;
	t1 = w1 * b1;
	b1 = a1 - t1;
	a1 = a1 + t1;
	t2 = w2 * b2;
	b2 = a2 - t2;
	a2 = a2 + t2;
	t3 = w3 * b3;
	b3 = a3 - t3;
	a3 = a3 + t3;

	return a0 + a1 + a2 + a3 + b0 + b1 + b2 + b3;
}