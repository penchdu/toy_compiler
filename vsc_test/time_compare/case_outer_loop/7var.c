int test(int n)
{
	int a = n + 1;
	int b = n + 2;
	int c = n + 3;
	int d = n + 4;
	int e = n + 5;
	int f = n + 6;

	a = b + c;
	b = c + d;
	c = d + e;
	d = e + f;
	e = f + a;
	f = a + b;

	return a + b + c + d + e + f;
}