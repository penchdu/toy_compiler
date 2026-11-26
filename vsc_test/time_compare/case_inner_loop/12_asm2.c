int test(int n)
{
	int v0 = n+1;
	int v1 = n+2;
	int v2 = n+3;
	int v3 = n+4;
	int v4 = n+5;
	int v5 = n+6;
	int v6 = n+7;
	int v7 = n+8;
	int v8 = n+9;
	int v9 = n+10;

	int i0 = n * 16625;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v2 + v3 * v5 + v8 - v7 + v4 - v9 + v6;
		v1 = v2 * v3 + v4 * v6 - v0 - v8 + v9 + v5 - v7;
		v2 = v3 * v4 + v5 * v7 - v8 + v1 + v9 + v6 - v0;
		v3 = v4 * v5 + v6 * v8 - v2 + v0 - v9 + v7 - v1;
		v4 = v5 * v6 + v7 * v9 - v3 + v1 + v0 - v2 - v8;
		v5 = v6 * v7 + v8 * v0 - v2 - v1 - v4 - v3 + v9;
		v6 = v7 * v8 + v9 * v1 - v0 + v3 + v2 + v4 + v5;
		v7 = v8 * v9 + v0 * v2 - v1 - v5 + v4 - v3 + v6;
		v8 = v9 * v0 + v1 * v3 + v4 + v6 + v5 + v2 - v7;
		v9 = v0 * v1 + v2 * v4 - v5 - v3 + v8 - v6 - v7;

		v0 = v1 * v2 + v3 * v5 + v8 - v7 + v4 - v9 + v6;
		v1 = v2 * v3 + v4 * v6 - v0 - v8 + v9 + v5 - v7;
		v2 = v3 * v4 + v5 * v7 - v8 + v1 + v9 + v6 - v0;
		v3 = v4 * v5 + v6 * v8 - v2 + v0 - v9 + v7 - v1;
		v4 = v5 * v6 + v7 * v9 - v3 + v1 + v0 - v2 - v8;
		v5 = v6 * v7 + v8 * v0 - v2 - v1 - v4 - v3 + v9;
		v6 = v7 * v8 + v9 * v1 - v0 + v3 + v2 + v4 + v5;
		v7 = v8 * v9 + v0 * v2 - v1 - v5 + v4 - v3 + v6;
		v8 = v9 * v0 + v1 * v3 + v4 + v6 + v5 + v2 - v7;
		v9 = v0 * v1 + v2 * v4 - v5 - v3 + v8 - v6 - v7;
	}
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9;
}
