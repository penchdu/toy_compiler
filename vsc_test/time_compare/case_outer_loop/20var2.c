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
	int v16 = n + 17;
	int v17 = n + 18;
	int v18 = n + 19;

	v0 = v1 - v2 * v3 * v5 - v15 - v9 - v6 - v8 - v10 + v16 * v11 - n * v4 - v14 * v13 * v18 - v12 + v7 - v17;
	v1 = v2 * v3 - v4 - v6 - v12 - v11 - v0 - v17 + v14 * v16 + v5 - v13 * n * v7 * v18 + v8 * v10 - v15 * v9;
	v2 = v3 * v4 + v5 + v7 * v11 * v14 * v12 - v9 - n + v17 - v18 - v0 + v10 - v13 - v6 + v8 + v1 + v15 + v16;
	v3 = v4 - v5 + v6 + v8 + v9 - v17 - v10 + v15 - v13 * v0 - v16 + v18 - v14 + v11 - v2 * v1 - n + v7 * v12;
	v4 = v5 + v6 + v7 + v9 * v1 + v13 - v15 * v16 + v0 * v14 - n - v11 - v12 + v2 * v17 * v3 + v10 - v18 * v8;
	v5 = v6 + v7 + v8 + v10 + v9 + v16 - v17 - v2 - v14 + v4 * v0 * v18 + v15 * v11 + v13 + v3 - v1 - n * v12;
	v6 = v7 - v8 - v9 - v11 - v3 + v2 + v13 + v0 - v5 + v12 * v15 - n * v10 - v4 + v18 * v17 + v14 + v16 * v1;
	v7 = v8 - v9 * v10 * v12 + v1 * v18 * v11 - n - v16 * v5 * v14 - v0 + v4 + v15 - v6 + v17 * v2 + v3 * v13;
	v8 = v9 * v10 - v11 - v13 + v3 + v6 * v7 * v16 - v17 - v18 - v0 * v4 * v5 * v2 * v1 + n + v14 - v15 - v12;
	v9 = v10 * v11 - v12 - v14 - v0 + v16 - v13 - v4 * v18 + v7 - v6 - v2 - v8 * v17 + v3 - n - v1 - v15 + v5;
	v10 = v11 * v12 * v13 * v15 * v3 + v2 * v0 + v7 + v18 * v4 - v9 - v5 * v6 - v17 * v16 - v14 * v8 * n + v1;
	v11 = v12 * v13 + v14 + v16 + v3 - v2 - v18 + n - v5 - v10 + v0 - v8 * v7 * v15 - v17 * v6 - v1 * v9 - v4;
	v12 = v13 + v14 * v15 * v17 - v11 * v6 + v16 + n * v3 - v4 - v2 + v8 * v18 * v7 - v5 - v1 - v10 - v0 + v9;
	v13 = v14 * v15 - v16 - v18 - v12 - v0 * v3 - v9 * v17 + v4 + v8 - v11 + v7 * n * v5 + v2 * v1 * v6 * v10;
	v14 = v15 + v16 * v17 * v0 + v8 + v18 - v12 - n * v11 + v4 * v5 - v9 * v10 - v13 - v6 - v7 * v3 + v2 + v1;
	v15 = v16 + v17 * v18 * v1 - v4 * v2 * v14 + v0 - v3 - v9 - v13 - v5 + v12 * v11 + v8 + v6 + v10 + v7 + n;
	v16 = v17 - v18 * v0 * v2 + v9 + v12 + v4 + v3 - v10 * v13 * v15 + v8 + n - v7 + v14 * v1 * v11 * v6 - v5;
	v17 = v18 + v0 * v1 * v3 + n * v5 + v11 + v16 * v4 + v2 * v12 * v14 + v9 * v8 - v13 - v7 + v6 - v15 - v10;
	v18 = v0 + v1 + v2 + v4 + v17 * v7 - v6 - v11 + v14 * v5 - n - v16 - v3 + v15 + v10 - v12 * v9 + v13 + v8;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18;
}
