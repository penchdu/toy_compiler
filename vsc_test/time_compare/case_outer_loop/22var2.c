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
	int v19 = n + 20;
	int v20 = n + 21;

	v0 = v1 * v2 + v3 * v5 - v18 - v11 + v16 - v19 - v15 - v4 - v9 + v17 - v6 - v20 - v12 - n - v8 - v14 + v7 - v13 + v10;
	v1 = v2 * v3 + v4 * v6 + v18 - v0 + v14 - n + v5 + v13 + v19 - v8 - v7 - v15 - v20 + v10 + v12 - v17 + v16 + v11 - v9;
	v2 = v3 * v4 + v5 * v7 - v12 - v19 + n + v1 - v6 - v11 - v15 - v9 + v14 + v20 - v0 - v16 - v13 - v10 + v17 - v8 + v18;
	v3 = v4 * v5 + v6 * v8 + v18 - v15 + v17 + v11 - v0 - v2 + n - v7 - v12 + v9 + v16 + v14 + v20 - v10 + v13 - v1 + v19;
	v4 = v5 * v6 + v7 * v9 + v13 + v20 - v12 + v1 + v19 - n - v17 - v11 + v3 - v10 + v8 - v14 - v2 - v0 - v18 - v15 + v16;
	v5 = v6 * v7 + v8 * v10 + v14 - v18 + v20 - v17 - v12 + v2 - v16 - v9 + v0 - v19 + v11 + n + v1 - v15 + v3 + v13 + v4;
	v6 = v7 * v8 + v9 * v11 - v13 + v0 + v12 - v3 - v14 - v2 + n + v4 + v15 - v18 + v17 + v20 + v19 - v1 + v10 - v16 + v5;
	v7 = v8 * v9 + v10 * v12 - v20 + v19 - v11 + v15 + v5 + v3 + v13 + n + v18 + v1 + v2 - v0 + v4 + v14 - v17 - v16 + v6;
	v8 = v9 * v10 + v11 * v13 + v19 + v4 + v14 + v1 - v3 - v5 - v15 + n - v16 + v18 - v7 + v12 - v2 - v17 + v6 - v0 - v20;
	v9 = v10 * v11 + v12 * v14 + v5 + v20 + v17 - v0 - v2 + n - v13 + v18 + v3 - v6 - v8 - v7 - v16 - v19 + v1 - v4 - v15;
	v10 = v11 * v12 + v13 * v15 + v3 - v9 + v17 - v14 + v18 + n + v7 - v6 + v5 + v8 - v1 + v20 - v4 + v0 + v19 + v16 + v2;
	v11 = v12 * v13 + v14 * v16 - v20 + v19 + v3 - v4 + v17 + v8 + v18 - v9 + v15 - v0 - v6 + v10 + v7 + v1 + v2 + n - v5;
	v12 = v13 * v14 + v15 * v17 + v18 - v11 + v20 - v0 + v3 - v4 + v5 + v6 + v19 - n - v10 + v7 - v1 - v2 + v9 + v8 + v16;
	v13 = v14 * v15 + v16 * v18 + v11 + v1 - v19 - v5 + v12 - v4 - v10 + v7 - v6 - v17 - v3 - v0 + n + v8 + v2 - v9 - v20;
	v14 = v15 * v16 + v17 * v19 + v4 + v5 - v3 + v6 + v2 + v10 - v7 - v9 - v13 + v18 - n + v8 + v20 - v1 - v0 + v11 + v12;
	v15 = v16 * v17 + v18 * v20 + v13 + v12 + v0 + v3 - v7 + v14 - v5 + v6 - v8 + v4 - n + v11 + v19 - v2 + v1 - v10 - v9;
	v16 = v17 * v18 + v19 * v0 - v20 + v5 - v6 + v7 - v1 + v4 + n - v12 - v15 - v3 - v10 - v8 + v11 - v14 + v13 + v2 - v9;
	v17 = v18 * v19 + v20 * v1 + v16 + v15 - v0 + v14 + v4 - v12 - v13 + v8 - v2 - v5 + v7 - v6 + v10 + n - v9 + v3 + v11;
	v18 = v19 * v20 + v0 * v2 + v3 - v13 - n + v9 - v12 + v7 - v6 + v10 - v5 + v8 - v11 - v15 - v16 - v14 - v17 - v4 - v1;
	v19 = v20 * v0 + v1 * v3 - v14 + v12 - v8 - n - v10 + v2 - v17 - v11 + v18 - v5 - v4 - v6 - v7 + v16 + v15 - v9 + v13;
	v20 = v0 * v1 + v2 * v4 - v11 + v16 - v3 - v9 + n - v13 - v7 - v6 - v19 + v18 - v12 - v5 - v15 - v17 - v8 + v14 - v10;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20;
}