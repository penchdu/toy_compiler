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

	v0 = v1 * v2 + v3 * v5 + v7 + v4 + v8 - v6 + n;
	v1 = v2 * v3 + v4 * v6 - v0 + v5 - v8 - v7 + n;
	v2 = v3 * v4 + v5 * v7 + v1 + v8 - v6 - n - v0;
	v3 = v4 * v5 + v6 * v8 - v1 - v7 + n + v2 - v0;
	v4 = v5 * v6 + v7 * v0 + v3 - v8 - v2 - v1 + n;
	v5 = v6 * v7 + v8 * v1 - v2 + v4 + v0 - n - v3;
	v6 = v7 * v8 + v0 * v2 + v5 + v1 + v4 + n - v3;
	v7 = v8 * v0 + v1 * v3 - v4 - n - v5 + v6 - v2;
	v8 = v0 * v1 + v2 * v4 - v5 - v7 - v3 + v6 + n;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8;
}