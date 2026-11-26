int test(int n)
{
	int a = n + 1;
	int b = n + 2;
	int c = n + 3;
	int d = n + 4;
	int e = n + 5;

	a = b + c;
	b = c + d;
	c = d + e;
	d = e + a;
	e = a + b;

	return a + b + c + d + e;
}