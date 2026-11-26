int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+3;

	int i0 = n * 73512;
	while ((i0 = i0 - 1) > 0)
	{
		a = b + c;
		b = c + a;
		c = a + b;

		a = b + c;
		b = c + a;
		c = a + b;
	}

	return a + b + c;
}
