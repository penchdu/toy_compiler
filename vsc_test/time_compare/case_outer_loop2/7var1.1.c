// loop=14292035
int test(int n)
{
	int v0 = n + 1;
	int v1 = n + 2;
	int v2 = n + 3;
	int v3 = n + 4;
	int v4 = n + 5;
	int v5 = n + 6;

	v0 = v3 + v5;
	v1 = v5 + v2;
	v2 = v0 + v3;
	v3 = v4 + v2;
	v4 = v2 + v3;
	v5 = v2 + v3;
	return v0 + v1 + v2 + v3 + v4 + v5;
}
