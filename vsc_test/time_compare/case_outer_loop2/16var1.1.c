// loop=8550000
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

	v0 = v7 + v4;
	v1 = v13 + v10;
	v2 = v10 + v3;
	v3 = v1 + v5;
	v4 = v10 + v12;
	v5 = v1 + v2;
	v6 = v10 + v7;
	v7 = v8 + v10;
	v8 = v4 + v14;
	v9 = v5 + v10;
	v10 = v14 + v6;
	v11 = v8 + v1;
	v12 = v1 + v9;
	v13 = v10 + v6;
	v14 = v10 + v8;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14;
}
