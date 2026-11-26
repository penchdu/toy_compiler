// loop=9908602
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

	v0 = v1 + v5;
	v1 = v9 + v7;
	v2 = v6 + v10;
	v3 = v9 + v2;
	v4 = v2 + v8;
	v5 = v3 + v10;
	v6 = v0 + v8;
	v7 = v6 + v0;
	v8 = v10 + v5;
	v9 = v10 + v7;
	v10 = v5 + v6;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10;
}
