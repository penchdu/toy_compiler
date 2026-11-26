// loop=4750000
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

	v0 = v2 - v6 * v5 + v1 - v7 + v8 - v3 + v4;
	v1 = v4 * v8 - v7 + v6 * v5 - v3 + v0 - v2;
	v2 = v5 * v0 - v6 - v7 * v4 * v1 * v3 + v8;
	v3 = v8 - v4 + v2 * v7 * v5 + v6 + v0 + v1;
	v4 = v3 + v2 + v7 * v0 - v8 * v1 + v6 + v5;
	v5 = v7 + v3 + v0 + v2 + v8 - v4 - v6 - v1;
	v6 = v0 * v3 * v2 * v8 + v4 + v1 * v5 + v7;
	v7 = v3 + v5 - v1 + v0 * v6 * v4 * v2 - v8;
	v8 = v7 + v6 + v5 - v4 + v1 - v2 + v3 - v0;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8;
}
