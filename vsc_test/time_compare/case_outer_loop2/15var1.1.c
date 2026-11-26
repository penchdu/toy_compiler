// loop=8605882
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

	v0 = v4 + v10;
	v1 = v6 + v2;
	v2 = v7 + v10;
	v3 = v6 + v4;
	v4 = v12 + v13;
	v5 = v11 + v1;
	v6 = v11 + v2;
	v7 = v4 + v13;
	v8 = v3 + v5;
	v9 = v5 + v7;
	v10 = v9 + v0;
	v11 = v5 + v6;
	v12 = v8 + v9;
	v13 = v3 + v1;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13;
}
