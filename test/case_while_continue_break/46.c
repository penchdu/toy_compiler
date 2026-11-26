int test(int dummy)
{
    int a = 0;

    while (a < 5)
    {
        {
            a = a + 1;

            break;
            a = a + 100;
        }
        a = a + 2;
    }

    a = a + 10;
    return a;
}