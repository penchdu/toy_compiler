int test(int n)
{
	int a = n+0;
	int b = n+1;
	int c = n+2;
	int d = n+0 - 3;
	int e = n+0 - 4;
	int f = n+0 - 5;
	int g = n+0 - 6;
	int h = n+7;
	int i = n+0 - 8;
	int j = n+9;
	int k = n+10;
	int l = n+0 - 11;
	int m = n+12;
	int o = n+0 - 13;
	int p = n+14;
	int q = n+15;
	int r = n+0 - 16;
	int t = n+0 - 17;
	int u = n+18;
	int v = n+0 - 19;
	int w = n+20;
	int x = n+21;
	int y = n+0 - 22;

	int i0 = n * 40971;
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
		v = w + x;
		w = x + y;
		x = y + a;
		y = a + b;
		a = t + u;
		b = v + w;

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
		v = w + x;
		w = x + y;
		x = y + a;
		y = a + b;
		a = t + u;
		b = v + w;
	}

	return a + b + c + d + e + f + g + h + i + j + k + l + m + o + p + q + r + t + u + v + w + x + y;
}
