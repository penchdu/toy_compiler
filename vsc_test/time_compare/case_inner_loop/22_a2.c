int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+3;
	int d = n+0-2;
	int e = n+0-3;
	int f = n+0-4;
	int g = n+0-5;
	int h = n+7;
	int i = n+8;
	int j = n+10;
	int k = n+11;
	int l = n+12;
	int m = n+0-11;
	int o = n+14;
	int p = n+14;
	int q = n+15;
	int r = n+0-16;
	int t = n+17;
	int u = n+18;
	int v = n+19;

	int i0 = n * 39520;
	while ((i0 = i0 - 1) > 0)
	{
		a = b + c;
		b = c + d;
		c = d + e;
		d = e + f;
		e = f + g;
		f = g + h;
		g = h + i;
		h = i + j;
		i = j + k;
		j = k + l;
		k = l + m;
		l = m + o;
		m = o + p;
		o = p + q;
		p = q + r;
		q = r + t;
		r = t + u;
		t = u + v;
		u = v + a;
		v = a + b;
		a = o + p;
		b = q + r;

		a = b + c;
		b = c + d;
		c = d + e;
		d = e + f;
		e = f + g;
		f = g + h;
		g = h + i;
		h = i + j;
		i = j + k;
		j = k + l;
		k = l + m;
		l = m + o;
		m = o + p;
		o = p + q;
		p = q + r;
		q = r + t;
		r = t + u;
		t = u + v;
		u = v + a;
		v = a + b;
		a = o + p;
		b = q + r;
	}

	return a + b + c + d + e + f + g + h + i + j + k + l + m + o + p + q + r + t + u + v;
}
