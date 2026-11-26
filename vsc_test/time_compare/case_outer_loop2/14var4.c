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
	int v12 = n + 13;

	v0 = v2 / v5 * v7 / v9 + v8 - v4 / v1 - v10 / v6 + v11 - v12 * v3;
	v1 = v10 + v4 * v3 + v9 + v8 + v11 - v0 / v7 * v5 / v2 * v6 / v12;
	v2 = v3 + v10 / v11 - v1 - v6 * v7 - v4 - v8 - v12 / v9 * v0 * v5;
	v3 = v1 / v12 - v11 / v6 + v7 - v10 * v9 * v8 * v4 + v5 - v0 * v2;
	v4 = v12 + v10 / v6 + v11 - v9 - v7 / v0 * v5 * v3 * v8 + v2 + v1;
	v5 = v1 + v0 / v6 * v8 * v11 / v3 + v12 / v9 - v7 + v10 / v4 * v2;
	v6 = v4 - v2 - v1 / v0 + v7 - v12 - v8 * v10 * v5 + v9 - v11 - v3;
	v7 = v9 - v12 / v3 + v8 * v10 * v2 - v1 / v11 * v6 * v5 * v4 / v0;
	v8 = v4 * v9 - v1 * v6 / v7 * v10 - v11 + v3 + v0 * v2 / v5 - v12;
	v9 = v7 * v3 / v11 + v5 + v1 / v2 / v4 / v6 + v0 / v10 + v12 / v8;
	v10 = v3 + v9 - v5 - v2 + v12 * v4 / v11 - v6 - v1 - v0 - v7 + v8;
	v11 = v5 / v7 - v3 - v1 - v9 + v4 + v2 - v0 * v12 / v6 * v10 / v8;
	v12 = v11 * v3 + v2 + v1 * v4 - v7 / v10 + v6 + v8 + v9 + v0 / v5;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12;
}
