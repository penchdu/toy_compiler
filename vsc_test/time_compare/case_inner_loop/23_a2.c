int test(int n)
{
	int a = n+1;
	int b = n+2;
	int c = n+0-2;
	int d = n+0-3;
	int e = n+4;
	int f = n+5;
	int g = n+0-6;
	int h = n+0-7;
	int i = n+0-8;
	int j = n+9;
	int k = n+10;
	int l = n+11;
	int m = n+0-12;
	int o = n+13;
	int p = n+14;
	int q = n+15;
	int r = n+0-16;
	int t = n+17;
	int u = n+18;
	int v = n+0-19;
	int w = n+20;

	int i0 = n * 44747;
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
		u = v + w;
		v = w + a;
		w = a + b;
		a = q + r;
		b = t + u;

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
		u = v + w;
		v = w + a;
		w = a + b;
		a = q + r;
		b = t + u;
	}

	return a + b + c + d + e + f + g + h + i + j + k + l + m + o + p + q + r + t + u + v + w;
}
