// loop=25830579
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;

	v0 = v2 + v1;
	v1 = v2 * v0;
	v2 = v0 - v1;
	return v0 + v1 + v2;
}
