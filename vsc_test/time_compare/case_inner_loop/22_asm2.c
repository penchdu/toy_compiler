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

	int i0 = n * 4280;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v2 + v3 * v5 + v9 - v11 - v13 - v14 - v7 - v15 + v16 + v12 - v18 + v10 - v17 + v4 - v8 + v6 + v19;
		v1 = v2 * v3 + v4 * v6 - v10 + v19 + v14 - v17 + v12 - v9 - v0 - v7 + v13 + v15 - v11 - v5 - v8 - v18 + v16;
		v2 = v3 * v4 + v5 * v7 + v17 + v15 - v6 + v14 + v9 + v16 + v10 - v19 + v13 + v8 - v18 - v0 - v11 + v1 - v12;
		v3 = v4 * v5 + v6 * v8 + v13 - v15 - v18 - v12 + v19 + v2 + v10 - v16 - v11 - v7 + v0 - v1 - v9 - v17 - v14;
		v4 = v5 * v6 + v7 * v9 - v8 - v19 + v1 - v11 + v2 - v14 + v17 + v18 + v0 + v13 + v10 + v3 - v15 - v16 + v12;
		v5 = v6 * v7 + v8 * v10 + v18 + v11 - v19 - v13 + v15 - v17 - v9 + v4 + v16 - v12 - v2 - v0 - v14 - v3 - v1;
		v6 = v7 * v8 + v9 * v11 - v0 + v19 - v5 - v17 - v10 - v1 + v18 + v2 + v16 - v3 + v4 - v12 + v13 - v15 + v14;
		v7 = v8 * v9 + v10 * v12 - v17 + v4 + v13 + v16 + v18 + v0 - v15 + v19 + v14 - v2 - v11 + v1 - v6 - v3 - v5;
		v8 = v9 * v10 + v11 * v13 - v0 + v15 - v6 - v18 - v5 + v7 - v17 + v14 + v12 + v2 - v16 + v3 + v4 + v19 + v1;
		v9 = v10 * v11 + v12 * v14 - v1 + v16 - v3 + v8 + v4 - v2 + v19 - v6 + v5 - v13 + v17 + v18 + v15 - v0 + v7;
		v10 = v11 * v12 + v13 * v15 + v4 + v16 + v6 + v5 - v19 - v8 - v17 + v18 - v2 + v9 + v0 + v14 + v7 + v1 + v3;
		v11 = v12 * v13 + v14 * v16 + v1 - v19 + v3 + v7 - v5 - v15 + v10 - v17 + v6 - v0 + v18 - v9 - v8 - v2 + v4;
		v12 = v13 * v14 + v15 * v17 + v10 + v18 + v0 + v7 + v9 - v8 - v6 - v1 + v16 + v3 - v4 + v2 + v19 - v11 - v5;
		v13 = v14 * v15 + v16 * v18 - v1 - v6 - v17 + v2 + v4 + v8 - v5 + v0 + v19 - v11 + v7 - v9 - v10 + v12 + v3;
		v14 = v15 * v16 + v17 * v19 - v8 + v11 - v12 + v5 + v9 + v7 - v10 + v3 + v2 + v6 - v1 - v18 + v4 + v13 - v0;
		v15 = v16 * v17 + v18 * v0 + v7 + v19 + v2 - v3 - v13 - v8 - v4 + v14 + v11 + v10 + v1 - v5 - v6 + v12 + v9;
		v16 = v17 * v18 + v19 * v1 - v6 + v5 - v12 - v13 + v9 + v11 + v3 - v14 - v2 - v8 - v10 - v7 + v0 + v15 - v4;
		v17 = v18 * v19 + v0 * v2 + v8 - v16 - v3 + v13 + v5 + v10 + v4 - v12 - v14 - v15 + v6 + v9 + v1 + v11 + v7;
		v18 = v19 * v0 + v1 * v3 + v14 - v16 - v2 + v5 + v6 - v4 - v8 + v12 + v11 + v13 + v15 - v7 + v10 + v17 + v9;
		v19 = v0 * v1 + v2 * v4 - v6 + v14 + v15 - v18 - v10 + v9 + v13 - v11 + v8 - v5 + v3 + v16 + v12 - v7 + v17;

		v0 = v1 * v2 + v3 * v5 + v9 - v11 - v13 - v14 - v7 - v15 + v16 + v12 - v18 + v10 - v17 + v4 - v8 + v6 + v19;
		v1 = v2 * v3 + v4 * v6 - v10 + v19 + v14 - v17 + v12 - v9 - v0 - v7 + v13 + v15 - v11 - v5 - v8 - v18 + v16;
		v2 = v3 * v4 + v5 * v7 + v17 + v15 - v6 + v14 + v9 + v16 + v10 - v19 + v13 + v8 - v18 - v0 - v11 + v1 - v12;
		v3 = v4 * v5 + v6 * v8 + v13 - v15 - v18 - v12 + v19 + v2 + v10 - v16 - v11 - v7 + v0 - v1 - v9 - v17 - v14;
		v4 = v5 * v6 + v7 * v9 - v8 - v19 + v1 - v11 + v2 - v14 + v17 + v18 + v0 + v13 + v10 + v3 - v15 - v16 + v12;
		v5 = v6 * v7 + v8 * v10 + v18 + v11 - v19 - v13 + v15 - v17 - v9 + v4 + v16 - v12 - v2 - v0 - v14 - v3 - v1;
		v6 = v7 * v8 + v9 * v11 - v0 + v19 - v5 - v17 - v10 - v1 + v18 + v2 + v16 - v3 + v4 - v12 + v13 - v15 + v14;
		v7 = v8 * v9 + v10 * v12 - v17 + v4 + v13 + v16 + v18 + v0 - v15 + v19 + v14 - v2 - v11 + v1 - v6 - v3 - v5;
		v8 = v9 * v10 + v11 * v13 - v0 + v15 - v6 - v18 - v5 + v7 - v17 + v14 + v12 + v2 - v16 + v3 + v4 + v19 + v1;
		v9 = v10 * v11 + v12 * v14 - v1 + v16 - v3 + v8 + v4 - v2 + v19 - v6 + v5 - v13 + v17 + v18 + v15 - v0 + v7;
		v10 = v11 * v12 + v13 * v15 + v4 + v16 + v6 + v5 - v19 - v8 - v17 + v18 - v2 + v9 + v0 + v14 + v7 + v1 + v3;
		v11 = v12 * v13 + v14 * v16 + v1 - v19 + v3 + v7 - v5 - v15 + v10 - v17 + v6 - v0 + v18 - v9 - v8 - v2 + v4;
		v12 = v13 * v14 + v15 * v17 + v10 + v18 + v0 + v7 + v9 - v8 - v6 - v1 + v16 + v3 - v4 + v2 + v19 - v11 - v5;
		v13 = v14 * v15 + v16 * v18 - v1 - v6 - v17 + v2 + v4 + v8 - v5 + v0 + v19 - v11 + v7 - v9 - v10 + v12 + v3;
		v14 = v15 * v16 + v17 * v19 - v8 + v11 - v12 + v5 + v9 + v7 - v10 + v3 + v2 + v6 - v1 - v18 + v4 + v13 - v0;
		v15 = v16 * v17 + v18 * v0 + v7 + v19 + v2 - v3 - v13 - v8 - v4 + v14 + v11 + v10 + v1 - v5 - v6 + v12 + v9;
		v16 = v17 * v18 + v19 * v1 - v6 + v5 - v12 - v13 + v9 + v11 + v3 - v14 - v2 - v8 - v10 - v7 + v0 + v15 - v4;
		v17 = v18 * v19 + v0 * v2 + v8 - v16 - v3 + v13 + v5 + v10 + v4 - v12 - v14 - v15 + v6 + v9 + v1 + v11 + v7;
		v18 = v19 * v0 + v1 * v3 + v14 - v16 - v2 + v5 + v6 - v4 - v8 + v12 + v11 + v13 + v15 - v7 + v10 + v17 + v9;
		v19 = v0 * v1 + v2 * v4 - v6 + v14 + v15 - v18 - v10 + v9 + v13 - v11 + v8 - v5 + v3 + v16 + v12 - v7 + v17;
	}
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + v19;
}
