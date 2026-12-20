int a[3];
int matrix[2][3];
int (*row)[3];

int main(void)
{
  row = matrix;
  if (sizeof *&a != sizeof a) return 1;
  if (sizeof *&*a != sizeof(int)) return 2;
  if (sizeof *&a[0] != sizeof(int)) return 3;
  if (sizeof *&matrix != sizeof matrix) return 4;
  if (sizeof *&matrix[0] != sizeof matrix[0]) return 5;
  if (sizeof *&*row != sizeof *row) return 6;

  if (&a[0] + 1 != &a[1]) return 7;
  if (&matrix[0] + 1 != &matrix[1]) return 8;
  if (&*row + 1 != row + 1) return 9;
  if (&*matrix + 1 != &matrix[1]) return 10;
  return 0;
}
