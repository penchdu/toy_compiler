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
	int v13 = n + 14;

	v0 = v5 * v13 + v11 * v4 + v12 * v8 - v2 * v3 + v6 / v1 - v7 - v10 / v9;
	v1 = v11 * v6 + v8 + v3 * v12 * v13 * v9 / v10 * v2 * v7 - v0 + v5 + v4;
	v2 = v11 / v0 * v1 + v4 * v7 + v8 / v12 - v5 / v13 * v10 + v3 * v9 + v6;
	v3 = v7 - v8 + v5 / v1 - v9 / v0 / v4 - v2 / v10 + v12 - v13 / v11 - v6;
	v4 = v8 * v12 + v11 * v6 * v2 * v13 - v7 * v10 - v1 - v9 - v5 + v3 / v0;
	v5 = v12 * v0 - v9 / v7 - v1 * v3 * v11 - v6 * v8 - v4 / v2 - v13 * v10;
	v6 = v8 * v2 / v11 / v7 + v5 - v9 * v3 / v4 + v10 / v12 / v0 - v1 / v13;
	v7 = v6 - v4 * v5 + v13 + v1 * v12 / v11 + v2 * v10 * v8 + v0 - v9 + v3;
	v8 = v12 - v3 + v4 * v10 + v13 * v1 - v0 * v9 - v5 + v7 - v11 - v2 / v6;
	v9 = v12 / v7 + v8 * v1 - v2 - v6 * v3 - v0 + v4 - v10 - v5 + v11 - v13;
	v10 = v6 * v13 - v8 / v11 / v4 / v3 - v0 / v2 - v7 / v1 - v12 / v5 - v9;
	v11 = v4 + v2 / v8 - v5 / v3 + v6 * v7 / v0 / v9 + v13 - v10 / v12 / v1;
	v12 = v4 * v1 - v11 - v2 - v6 * v8 / v3 - v7 + v9 * v10 / v0 + v13 - v5;
	v13 = v10 - v4 * v11 + v8 * v2 * v1 * v6 - v12 - v5 - v7 * v3 * v0 - v9;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13;
}
