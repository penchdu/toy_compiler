int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+3;
	int d = n+4;
	int e = n+5;

	int i0 = n * 112273;
	while ((i0 = i0 - 1) > 0)
	{
		a = b + c;
		b = c + d;
		c = d + e;
		d = e + a;
		e = a + b;

		a = b + c;
		b = c + d;
		c = d + e;
		d = e + a;
		e = a + b;
	}

	return a + b + c + d + e;
}
