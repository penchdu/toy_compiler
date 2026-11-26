// loop=11000000
int test(int n)
{
	int a00 = n + 1;
	int a01 = n + 2;
	int a10 = n + 3;
	int a11 = n + 4;
	int b00 = n + 5;
	int b01 = n + 6;
	int b10 = n + 7;
	int b11 = n + 8;
	int c00 = n + 9;
	int c01 = n + 10;
	int c10 = n + 11;
	int c11 = n + 12;

	c00 = a00 * b00 + a01 * b10;
	c01 = a00 * b01 + a01 * b11;
	c10 = a10 * b00 + a11 * b10;
	c11 = a10 * b01 + a11 * b11;

	return c00 + c01 + c10 + c11;
}