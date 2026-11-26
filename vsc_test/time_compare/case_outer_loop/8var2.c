int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;
	int v3 = n + 4;
	int v4 = n + 5;
	int v5 = n + 6;
	int v6 = n + 7;

	v0 = v1 * v2 + v3 * v5 + v4 + v6 - n;
	v1 = v2 * v3 + v4 * v6 - v0 - v5 - n;
	v2 = v3 * v4 + v5 * v0 - v6 - n + v1;
	v3 = v4 * v5 + v6 * v1 - v2 - n + v0;
	v4 = v5 * v6 + v0 * v2 - v3 - v1 - n;
	v5 = v6 * v0 + v1 * v3 + v4 + n - v2;
	v6 = v0 * v1 + v2 * v4 - v5 + v3 - n;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6;
}