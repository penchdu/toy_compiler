// loop=7260163
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;
	int v3 = n + 4;
	int v4 = n + 5;
	int v5 = n + 6;
	int v6 = n + 7;

	v0 = v1 * v5 * v6 * v2 - v4 + v3;
	v1 = v5 * v6 * v0 * v2 - v3 + v4;
	v2 = v3 + v6 - v0 - v1 + v4 + v5;
	v3 = v0 * v2 + v4 * v5 + v6 - v1;
	v4 = v0 - v1 * v5 - v3 * v2 * v6;
	v5 = v4 + v3 - v2 - v0 + v6 * v1;
	v6 = v5 * v0 - v3 * v2 * v4 * v1;
	return v0 + v1 + v2 + v3 + v4 + v5 + v6;
}
