int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;
	int v3 = n + 4;
	int v4 = n + 5;

	v0 = v1 / v2 + v3 / v4 + 1;
	v1 = v2 / v3 + v4 / v0 + 1;
	v2 = v3 / v4 + v0 / v1 + 1;
	v3 = v4 / v0 + v1 / v2 + 1;
	v4 = v0 / v1 + v2 / v3 + 1;
	return v0 + v1 + v2 + v3 + v4;
}