int test(int n)
{
	int a = n + 1;
	int b = n + 2;
	int c = n + 3;
	int d = n + 4;

	a = b + c;
	b = c + d;
	c = d + a;
	d = a + b;

	return a + b + c + d;
}