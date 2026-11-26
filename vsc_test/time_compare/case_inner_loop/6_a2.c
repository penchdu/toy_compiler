int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+3;
	int d = n+4;

	int i0 = n * 109140;
	while ((i0 = i0 - 1) > 0)
	{
		a = b + c;
		b = c + d;
		c = d + a;
		d = a + b;

		a = b + c;
		b = c + d;
		c = d + a;
		d = a + b;
	}

	return a + b + c + d;
}
