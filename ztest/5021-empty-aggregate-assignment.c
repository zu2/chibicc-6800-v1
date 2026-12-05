int main(int argc,char **atgv)
{
  int i = 0;
  struct EmptyS {} s[8], rs;
  struct EmptyU {} u[8], ru;

  s[i] = rs;

  u[i] = ru;

  return 0;
}

