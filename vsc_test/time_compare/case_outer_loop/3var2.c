int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;

	v0 = v1 + v0 + n;
//	v1 = v1 * v0 + n;
//	n = v0 - v1 + n;

	return v0; // + v1 + n;
}
