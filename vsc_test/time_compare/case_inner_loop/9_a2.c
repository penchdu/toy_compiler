int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+3;
	int d = n+4;
	int e = n+5;
	int f = n+6;
	int g = n+7;

	int i0 = n * 101888;
	while ((i0 = i0 - 1) > 0)
	{
		a = b + c;
		b = c + d;
		c = d + e;
		d = e + f;
		e = f + g;
		f = g + a;
		g = a + b;

		a = b + c;
		b = c + d;
		c = d + e;
		d = e + f;
		e = f + g;
		f = g + a;
		g = a + b;
	}

	return a + b + c + d + e + f + g;
}
