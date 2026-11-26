// loop=9063218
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

	v0 = v1 + v3;
	v1 = v8 + v10;
	v2 = v9 + v1;
	v3 = v2 + v10;
	v4 = v5 + v3;
	v5 = v8 + v2;
	v6 = v5 + v0;
	v7 = v8 + v12;
	v8 = v5 + v2;
	v9 = v0 + v5;
	v10 = v1 + v2;
	v11 = v7 + v0;
	v12 = v1 + v0;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12;
}
