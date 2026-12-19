program hello
  integer :: i, s
  s = 0
  do i = 1, 9
    s = s + i
  end do
  print *, "Fortran 版：", s
end program hello
