// loop=1000000
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;
	int v3 = n + 4;
	int v4 = n + 5;
	int v5 = n + 6;
	int v6 = n + 7;
	int v7 = n + 8;
	int v8 = n + 9;
	int v9 = n + 10;
	int v10 = n + 11;
	int v11 = n + 12;

	v0 = v2 - v3 * v9 - v4 / v8 - v11 - v10 * v6 / v1 - v5 * v7;
	v1 = v3 + v0 * v2 / v7 - v5 / v9 - v6 * v4 * v8 - v11 * v10;
	v2 = v10 / v7 - v6 + v9 * v1 - v5 * v11 + v3 + v4 + v0 * v8;
	v3 = v5 + v7 / v1 * v8 - v4 / v2 * v11 + v6 * v10 * v0 / v9;
	v4 = v3 / v0 - v1 + v7 - v2 + v9 / v8 * v5 - v11 * v6 / v10;
	v5 = v10 * v9 / v4 / v6 * v3 * v1 - v11 / v0 + v7 / v8 - v2;
	v6 = v7 + v0 + v4 + v8 / v11 + v3 - v9 - v2 * v5 * v10 * v1;
	v7 = v2 * v1 / v4 * v9 / v8 / v5 * v11 + v10 - v6 * v3 / v0;
	v8 = v7 + v5 - v3 / v11 - v1 + v9 + v2 / v6 + v0 + v10 - v4;
	v9 = v0 * v5 - v2 / v8 * v4 * v7 * v1 - v11 * v10 / v3 - v6;
	v10 = v9 + v8 * v6 + v1 / v5 - v4 + v7 - v0 / v3 - v11 + v2;
	v11 = v6 / v0 - v10 / v5 * v3 + v7 - v8 / v4 * v9 * v2 / v1;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11;
}
