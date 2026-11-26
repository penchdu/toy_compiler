int test(int p0)
{
    int c0 = 0;

    int v0 = p0;
    int v1 = 4;
    int v2 = 6;
    int v3 = 12;
    int v4 = 11;

    c0 = 3;
    while ((c0 = c0 - 1) > 0)
    {
        if (v2 != v1)
        {
            v2 = v0 + 3;
            v1 = (v3 + v4) / 3;
        }
        else
        {
            v2 = v2 + 0;
            v3 = (v0 - v0) / 3;
            v1 = v4 - 1;
            v0 = (v1 - v3) / 3;
        }
        break;
        {
            v1 = (v3 - v4) / 4;
        }
    }

    if ((v0 - v1))
    {
        v2 = v1 + 1;
    }
    else
    {
        v4 = (v3 + v0) / 2 + 0;
    }


    return v0 + v1 + v2 + v3 + v4 + c0;
}
