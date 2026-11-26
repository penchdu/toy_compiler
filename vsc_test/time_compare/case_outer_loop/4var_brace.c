int test(int n)
{
	int a = n + 1;
	int b = n + 2;
	int c = n + 3;

	{
		a = b + c;
		b = c + a;
		c = a + b;
	}

	return a + b + c;
}
