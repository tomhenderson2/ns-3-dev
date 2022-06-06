#ifndef NS_MPI_FORWARD_DECLARES
#define NS_MPI_FORWARD_DECLARES

extern "C"{
  struct ompi_communicator_t{};
  typedef ompi_communicator_t * MPI_Comm;
};

#endif //NS_MPI_FORWARD_DECLARES