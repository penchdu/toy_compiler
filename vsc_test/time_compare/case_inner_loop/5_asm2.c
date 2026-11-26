int test(int n)
{
	int v0 = n+1;
	int v1 = n+2;
	int v2 = n+3;

	int i0 = n * 53540;
	while ((i0 = i0 - 1) > 0)
	{
		v0 = v1 * v2;
		v1 = v2 * v0;
		v2 = v0 * v1;

		v0 = v1 * v2;
		v1 = v2 * v0;
		v2 = v0 * v1;
	}
	return v0 + v1 + v2;
}
