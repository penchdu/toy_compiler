int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+3;
	int d = n+3;
	int e = n+4;
	int f = n+6;
	int g = n+7;
	int h = n+8;
	int i = n+9;

	int i0 = n * 85940;
	while ((i0 = i0 - 1) > 0)
	{
		a = b * c;
		b = c + d;
		c = d + e;
		d = e + f;
		e = f * g;
		f = g - h;
		g = h * i;
		h = a + e;
		i = a * d;

		a = b * c;
		b = c + d;
		c = d + e;
		d = e + f;
		e = f * g;
		f = g - h;
		g = h * i;
		h = a + e;
		i = a * d;
	}
	return a + b + c + d + e + f + g + h + i;
}
