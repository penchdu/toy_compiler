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
	int v13 = n+14;
	int v14 = n+15;
	int v15 = n+16;
	int v16 = n+17;
	int v17 = n+18;
	int v18 = n+19;
	int v19 = n+20;
	int v20 = n+21;
	int v21 = n+22;
	int v22 = n+23;

	int i0 = n * 6399;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v3 + v5 * v7 + v2 - v4 + v6 - v8 + v9 - v10 + v11 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v1 = v2 * v4 + v6 * v8 + v0 - v3 + v5 - v7 + v9 - v10 + v11 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v2 = v3 * v5 + v7 * v9 + v0 - v1 + v4 - v6 + v8 - v10 + v11 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v3 = v4 * v6 + v8 * v10 + v0 - v1 + v2 - v5 + v7 - v9 + v11 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v4 = v5 * v7 + v9 * v11 + v0 - v1 + v2 - v3 + v6 - v8 + v10 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v5 = v6 * v8 + v10 * v12 + v0 - v1 + v2 - v3 + v4 - v7 + v9 - v11 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v6 = v7 * v9 + v11 * v13 + v0 - v1 + v2 - v3 + v4 - v5 + v8 - v10 + v12 - v14 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v7 = v8 * v10 + v12 * v14 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v9 + v11 - v13 + v15 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v8 = v9 * v11 + v13 * v15 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v10 - v12 + v14 - v16 + v17 - v18 + v19 - v20 + v21 - v22;
		v9 = v10 * v12 + v14 * v16 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v11 + v13 - v15 + v17 - v18 + v19 - v20 + v21 - v22;
		v10 = v11 * v13 + v15 * v17 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v12 - v14 + v16 - v18 + v19 - v20 + v21 - v22;
		v11 = v12 * v14 + v16 * v18 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v13 + v15 - v17 + v19 - v20 + v21 - v22;
		v12 = v13 * v15 + v17 * v19 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v11 + v14 - v16 + v18 - v20 + v21 - v22;
		v13 = v14 * v16 + v18 * v20 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v11 + v12 - v15 + v17 - v19 + v21 - v22;
		v14 = v15 * v17 + v19 * v21 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v11 + v12 - v13 + v16 - v18 + v20 - v22;
		v15 = v16 * v18 + v20 * v22 + v0 - v1 + v2 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v11 + v12 - v13 + v14 - v17 + v19 - v21;
		v16 = v17 * v19 + v21 * v0 + v1 - v2 + v3 - v4 + v5 - v6 + v7 - v8 + v9 - v10 + v11 - v12 + v13 - v14 + v15 - v18 + v20 - v22;
		v17 = v18 * v20 + v22 * v1 + v0 - v2 + v3 - v4 + v5 - v6 + v7 - v8 + v9 - v10 + v11 - v12 + v13 - v14 + v15 - v16 + v19 - v21;
		v18 = v19 * v21 + v0 * v2 + v1 - v3 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v11 + v12 - v13 + v14 - v15 + v16 - v17 + v20 - v22;
		v19 = v20 * v22 + v1 * v3 + v0 - v2 + v4 - v5 + v6 - v7 + v8 - v9 + v10 - v11 + v12 - v13 + v14 - v15 + v16 - v17 + v18 - v21;
		v20 = v21 * v0 + v2 * v4 + v1 - v3 + v5 - v6 + v7 - v8 + v9 - v10 + v11 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v22;
		v21 = v22 * v1 + v3 * v5 + v0 - v2 + v4 - v6 + v7 - v8 + v9 - v10 + v11 - v12 + v13 - v14 + v15 - v16 + v17 - v18 + v19 - v20;
		v22 = v0 * v2 + v4 * v6 + v1 - v3 + v5 - v7 + v8 - v9 + v10 - v11 + v12 - v13 + v14 - v15 + v16 - v17 + v18 - v19 + v20 - v21;
	}
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20 + v21 + v22;
}
