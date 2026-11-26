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

	int i0 = n * 7904;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v2 + v3 * v5 + v9 + v15 - v12 - v21 + v17 - v18 - v6 + v16 + v20 - v7 + v11 + v13 - v22 + v4 + v10 + v8 - v14 + v19;
		v1 = v2 * v3 + v4 * v6 + v7 - v8 + v22 - v10 + v17 - v13 + v9 - v14 - v15 + v5 - v21 - v12 - v16 - v19 + v0 + v20 + v18 - v11;
		v2 = v3 * v4 + v5 * v7 - v20 + v9 - v13 + v16 + v11 - v19 - v6 + v10 + v17 - v15 - v14 - v18 + v12 + v22 - v8 + v1 - v0 + v21;
		v3 = v4 * v5 + v6 * v8 + v1 + v7 + v18 + v20 + v11 - v9 - v22 + v2 - v10 - v17 + v13 - v15 + v12 - v14 + v16 - v21 + v19 - v0;
		v4 = v5 * v6 + v7 * v9 + v19 - v13 - v21 + v17 - v0 - v3 + v2 - v12 + v10 - v20 - v18 + v15 - v22 - v8 + v16 + v1 - v11 - v14;
		v5 = v6 * v7 + v8 * v10 + v9 + v21 + v15 + v1 - v0 + v2 + v12 - v11 - v17 + v14 - v3 - v18 - v4 + v16 - v20 + v13 - v22 - v19;
		v6 = v7 * v8 + v9 * v11 + v1 + v14 + v15 + v12 + v18 + v20 + v3 - v2 + v10 - v17 - v5 - v13 - v4 - v22 - v16 - v19 - v21 + v0;
		v7 = v8 * v9 + v10 * v12 + v15 + v20 + v19 + v2 + v13 + v5 - v0 - v3 - v18 - v17 - v21 - v16 + v1 - v4 + v6 - v11 - v22 + v14;
		v8 = v9 * v10 + v11 * v13 - v7 - v18 + v20 + v6 + v19 - v16 - v1 + v2 - v3 + v4 + v22 - v21 - v12 + v17 + v5 + v0 + v15 - v14;
		v9 = v10 * v11 + v12 * v14 + v0 - v5 - v16 + v19 - v2 + v15 - v7 - v6 + v4 + v21 + v3 - v1 - v20 - v17 + v22 - v13 - v8 + v18;
		v10 = v11 * v12 + v13 * v15 - v16 - v14 + v18 - v9 + v17 - v4 + v8 + v7 - v2 + v3 - v22 - v19 - v21 - v5 + v6 - v20 - v1 + v0;
		v11 = v12 * v13 + v14 * v16 + v10 + v2 - v8 - v5 + v17 - v18 - v6 - v0 + v4 + v1 - v7 - v3 - v21 - v19 + v15 + v20 + v9 + v22;
		v12 = v13 * v14 + v15 * v17 + v21 - v20 - v10 - v5 - v16 - v22 - v3 + v6 - v18 + v9 + v19 - v11 + v1 - v2 + v7 - v0 + v4 - v8;
		v13 = v14 * v15 + v16 * v18 - v20 + v2 - v0 - v10 + v4 - v11 - v12 + v9 - v22 + v7 + v19 - v3 - v21 - v5 - v1 - v17 - v8 + v6;
		v14 = v15 * v16 + v17 * v19 - v6 - v20 - v21 - v0 + v4 + v8 + v9 - v2 + v18 - v13 + v11 + v3 - v12 + v5 - v1 + v10 - v7 - v22;
		v15 = v16 * v17 + v18 * v20 - v5 - v7 + v8 - v2 - v6 - v19 - v0 + v10 - v12 + v13 + v14 + v21 + v4 - v9 + v3 + v22 - v11 - v1;
		v16 = v17 * v18 + v19 * v21 + v8 - v7 - v6 + v3 - v4 + v22 + v1 - v10 + v20 + v13 - v9 + v11 + v5 - v0 - v15 + v12 - v2 - v14;
		v17 = v18 * v19 + v20 * v22 + v9 - v11 + v7 + v3 - v1 + v21 - v16 - v4 - v14 - v2 - v6 + v15 - v13 + v5 + v10 + v12 + v0 + v8;
		v18 = v19 * v20 + v21 * v0 - v14 + v8 + v9 + v12 + v6 + v16 - v13 - v2 + v4 - v11 + v15 - v7 + v10 - v3 + v17 - v22 - v5 + v1;
		v19 = v20 * v21 + v22 * v1 - v0 + v17 - v11 + v6 - v14 - v8 + v16 - v5 + v9 - v12 - v3 - v2 + v7 - v18 + v15 - v10 - v13 + v4;
		v20 = v21 * v22 + v0 * v2 + v4 - v17 - v7 + v1 - v10 - v15 - v8 - v19 - v14 - v16 - v5 + v9 - v3 + v18 - v13 - v12 - v11 - v6;
		v21 = v22 * v0 + v1 * v3 + v11 - v19 - v10 + v20 + v17 + v18 + v16 - v9 - v12 - v15 - v8 - v4 + v13 - v6 + v2 - v5 - v7 + v14;
		v22 = v0 * v1 + v2 * v4 + v5 - v16 + v14 + v12 + v8 + v6 + v15 + v3 + v11 - v20 - v18 - v7 - v13 - v21 + v17 + v9 + v10 - v19;
	}
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19 + v20 + v21 + v22;
}