/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "cores/VideoPlayer/VideoRenderers/HwDecRender/MediaCodecSurfaceCaptureQueue.h"

#include <utility>
#include <vector>

#include <gtest/gtest.h>

using namespace KODI::RENDERING::CAPTURE;

TEST(TestMediaCodecSurfaceCaptureQueue, CompletesRequestsInFifoOrder)
{
  CMediaCodecSurfaceCaptureQueue queue;
  std::vector<int> completed;

  queue.Push(640, 360,
             [&completed](CaptureResult result)
             {
               EXPECT_EQ(result.width, 640u);
               completed.push_back(1);
             });
  queue.Push(320, 180,
             [&completed](CaptureResult result)
             {
               EXPECT_EQ(result.width, 320u);
               completed.push_back(2);
             });

  ASSERT_FALSE(queue.empty());
  EXPECT_EQ(queue.front().width, 640u);
  EXPECT_EQ(queue.front().height, 360u);

  CaptureResult firstResult;
  firstResult.width = 640;
  queue.CompleteFront(std::move(firstResult));

  ASSERT_FALSE(queue.empty());
  EXPECT_EQ(queue.front().width, 320u);
  EXPECT_EQ(queue.front().height, 180u);

  CaptureResult secondResult;
  secondResult.width = 320;
  queue.CompleteFront(std::move(secondResult));

  EXPECT_TRUE(queue.empty());
  EXPECT_EQ(completed, (std::vector<int>{1, 2}));
}

TEST(TestMediaCodecSurfaceCaptureQueue, FailedRequestDoesNotDropFollowingRequest)
{
  CMediaCodecSurfaceCaptureQueue queue;
  bool firstFailed{false};
  bool secondCompleted{false};

  queue.Push(640, 360, [&firstFailed](CaptureResult result) { firstFailed = result.width == 0; });
  queue.Push(320, 180,
             [&secondCompleted](CaptureResult result) { secondCompleted = result.width == 320; });

  queue.FailFront();

  ASSERT_FALSE(queue.empty());
  EXPECT_EQ(queue.front().width, 320u);
  CaptureResult result;
  result.width = 320;
  queue.CompleteFront(std::move(result));

  EXPECT_TRUE(firstFailed);
  EXPECT_TRUE(secondCompleted);
  EXPECT_TRUE(queue.empty());
}

TEST(TestMediaCodecSurfaceCaptureQueue, FailsAllPendingRequests)
{
  CMediaCodecSurfaceCaptureQueue queue;
  int failedCount{0};
  const auto failCapture = [&failedCount](CaptureResult result)
  {
    EXPECT_EQ(result.width, 0u);
    ++failedCount;
  };
  queue.Push(640, 360, failCapture);
  queue.Push(320, 180, failCapture);

  queue.FailAll();

  EXPECT_TRUE(queue.empty());
  EXPECT_EQ(failedCount, 2);
}
