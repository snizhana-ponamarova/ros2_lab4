FROM ros:lyrical-ros-base

RUN apt-get update && apt-get install -y \
    build-essential cmake python3-colcon-common-extensions \
    libboost-dev \
    ros-lyrical-ament-cmake-gtest ros-lyrical-ament-cmake-gmock \
    ros-lyrical-rtest ros-lyrical-std-msgs ros-lyrical-std-srvs \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /ros2_lab4

RUN echo 'source /opt/ros/lyrical/setup.bash' >> /root/.bashrc

CMD ["bash"]