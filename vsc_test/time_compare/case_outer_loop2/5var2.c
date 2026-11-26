// loop=18819048
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;
	int v3 = n + 4;

	v0 = v3 - v2 * v1;
	v1 = v2 * v3 + v0;
	v2 = v0 + v1 + v3;
	v3 = v2 + v1 + v0;
	return v0 + v1 + v2 + v3;
}
