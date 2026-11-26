// loop=12122000
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;

	v0 = v2 / v1;
	v1 = v0 / v2;
	v2 = v1 * v0;
	return v0 + v1 + v2;
}
