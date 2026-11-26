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
	int v10 = n+11;
	int v11 = n+12;
	int v12 = n+13;

	int i0 = n * 10252;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v2 + v3 * v5 + v11 - v7 + v8 + v10 - v6 + v4 - v12 - v9;
		v1 = v2 * v3 + v4 * v6 - v11 - v0 - v8 + v10 - v12 - v9 - v5 + v7;
		v2 = v3 * v4 + v5 * v7 - v1 - v12 - v0 - v11 - v9 + v6 + v10 + v8;
		v3 = v4 * v5 + v6 * v8 - v12 - v11 - v1 + v7 + v10 - v2 - v9 + v0;
		v4 = v5 * v6 + v7 * v9 + v12 - v0 + v11 + v3 + v10 - v8 + v1 - v2;
		v5 = v6 * v7 + v8 * v10 - v4 - v9 - v12 + v0 - v1 + v2 + v3 - v11;
		v6 = v7 * v8 + v9 * v11 - v4 - v12 + v1 - v5 - v0 + v2 + v3 + v10;
		v7 = v8 * v9 + v10 * v12 + v0 + v3 - v1 + v5 + v4 - v6 + v2 + v11;
		v8 = v9 * v10 + v11 * v0 + v7 - v1 - v4 - v6 + v5 + v3 - v2 - v12;
		v9 = v10 * v11 + v12 * v1 - v3 + v5 + v4 - v8 + v0 + v2 + v7 - v6;
		v10 = v11 * v12 + v0 * v2 + v7 + v9 - v1 + v5 - v4 + v6 + v8 - v3;
		v11 = v12 * v0 + v1 * v3 - v9 - v2 - v4 - v10 + v5 - v6 - v7 + v8;
		v12 = v0 * v1 + v2 * v4 - v10 - v3 + v6 - v9 - v7 + v11 - v8 + v5;

		v0 = v1 * v2 + v3 * v5 + v11 - v7 + v8 + v10 - v6 + v4 - v12 - v9;
		v1 = v2 * v3 + v4 * v6 - v11 - v0 - v8 + v10 - v12 - v9 - v5 + v7;
		v2 = v3 * v4 + v5 * v7 - v1 - v12 - v0 - v11 - v9 + v6 + v10 + v8;
		v3 = v4 * v5 + v6 * v8 - v12 - v11 - v1 + v7 + v10 - v2 - v9 + v0;
		v4 = v5 * v6 + v7 * v9 + v12 - v0 + v11 + v3 + v10 - v8 + v1 - v2;
		v5 = v6 * v7 + v8 * v10 - v4 - v9 - v12 + v0 - v1 + v2 + v3 - v11;
		v6 = v7 * v8 + v9 * v11 - v4 - v12 + v1 - v5 - v0 + v2 + v3 + v10;
		v7 = v8 * v9 + v10 * v12 + v0 + v3 - v1 + v5 + v4 - v6 + v2 + v11;
		v8 = v9 * v10 + v11 * v0 + v7 - v1 - v4 - v6 + v5 + v3 - v2 - v12;
		v9 = v10 * v11 + v12 * v1 - v3 + v5 + v4 - v8 + v0 + v2 + v7 - v6;
		v10 = v11 * v12 + v0 * v2 + v7 + v9 - v1 + v5 - v4 + v6 + v8 - v3;
		v11 = v12 * v0 + v1 * v3 - v9 - v2 - v4 - v10 + v5 - v6 - v7 + v8;
		v12 = v0 * v1 + v2 * v4 - v10 - v3 + v6 - v9 - v7 + v11 - v8 + v5;
	}
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12;
}
