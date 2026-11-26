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
	int v14 = n + 15;
	int v15 = n + 16;

	v0 = v1 - v2 + v3 + v5 + v14 + v8 + v10 * v13 + v11 - v6 + v12 * v7 * v15 - v9 * v4 + n;
	v1 = v2 * v3 - v4 - v6 * v12 + v13 - v15 - v10 * v8 + n - v0 - v9 - v5 + v11 - v14 * v7;
	v2 = v3 - v4 * v5 * v7 - n - v12 * v10 - v6 - v8 * v0 - v13 * v11 + v15 - v9 * v14 - v1;
	v3 = v4 + v5 - v6 - v8 - v13 + v0 + n + v10 + v11 - v12 - v1 * v7 + v14 * v9 - v15 - v2;
	v4 = v5 + v6 + v7 + v9 + v3 - v14 + v13 - n - v2 - v15 * v11 + v0 * v8 + v10 - v12 + v1;
	v5 = v6 * v7 - v8 - v10 * v4 * v13 * v2 + v14 * v9 - v15 * n * v12 + v11 - v1 * v0 * v3;
	v6 = v7 + v8 * v9 * v11 - v3 - v13 + n * v1 * v12 - v15 - v14 * v5 * v0 - v2 + v4 - v10;
	v7 = v8 - v9 + v10 + v12 - v13 + v3 * v5 + v14 * v1 - v0 * v6 + v15 + v11 - v2 + n + v4;
	v8 = v9 * v10 + v11 + v13 - v6 - v14 * n - v0 - v3 * v15 * v1 + v5 + v12 * v7 - v2 * v4;
	v9 = v10 * v11 + v12 + v14 + v4 - v15 * v6 + v7 - n + v5 - v0 + v13 * v3 - v8 + v2 * v1;
	v10 = v11 - v12 * v13 * v15 + v9 * v6 * v8 - n * v14 + v5 + v4 + v0 - v7 + v2 * v1 - v3;
	v11 = v12 + v13 + v14 + v0 * n - v10 * v4 + v6 - v2 + v7 - v5 - v8 - v15 - v3 * v9 - v1;
	v12 = v13 * v14 + v15 + v1 + v10 + v9 * v4 - v3 * v11 * n - v5 + v6 + v7 * v2 - v0 + v8;
	v13 = v14 * v15 - v0 - v2 + v7 - v8 - v6 + v3 * v4 * v12 * v5 + v9 * v11 * v10 + n - v1;
	v14 = v15 + v0 - v1 - v3 - v12 - v10 + n + v2 * v6 * v7 + v9 * v8 - v13 + v5 - v11 * v4;
	v15 = v0 - v1 + v2 + v4 - v14 - v10 + v12 * v13 + v6 + v7 * v11 * v8 * n + v3 * v5 - v9;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15;
}
