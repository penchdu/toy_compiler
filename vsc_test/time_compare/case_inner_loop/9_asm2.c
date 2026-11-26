int test(int n)
{
	int v0 = n+1;
	int v1 = n+2;
	int v2 = n+3;
	int v3 = n+4;
	int v4 = n+5;
	int v5 = n+6;
	int v6 = n+7;

	int i0 = n * 28391;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v2 + v3 * v5 + v4 + v6;
		v1 = v2 * v3 + v4 * v6 - v0 - v5;
		v2 = v3 * v4 + v5 * v0 - v6 + v1;
		v3 = v4 * v5 + v6 * v1 - v2 + v0;
		v4 = v5 * v6 + v0 * v2 - v3 - v1;
		v5 = v6 * v0 + v1 * v3 + v4 - v2;
		v6 = v0 * v1 + v2 * v4 - v5 + v3;

		v0 = v1 * v2 + v3 * v5 + v4 + v6;
		v1 = v2 * v3 + v4 * v6 - v0 - v5;
		v2 = v3 * v4 + v5 * v0 - v6 + v1;
		v3 = v4 * v5 + v6 * v1 - v2 + v0;
		v4 = v5 * v6 + v0 * v2 - v3 - v1;
		v5 = v6 * v0 + v1 * v3 + v4 - v2;
		v6 = v0 * v1 + v2 * v4 - v5 + v3;
	}
	return v0 + v1 + v2 + v3 + v4 + v5 + v6;
}
