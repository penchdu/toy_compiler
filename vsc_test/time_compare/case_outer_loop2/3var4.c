// loop=32086093
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;

	v0 = v1;
	v1 = v0;
	return v0 + v1;
}
