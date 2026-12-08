#include "timeseq-processor-shared.hpp"

TEST(TimeSeqProcessorDuration, DurationWithTriggerShouldNotAllowGateActionsWithoutTriggerDivision) {
    testing::NiceMock<MockEventListener> mockEventListener;
    testing::NiceMock<MockTriggerHandler> mockTriggerHandler;
    testing::NiceMock<MockSampleRateReader> mockSampleRateReader;
    ProcessorLoader processorLoader(nullptr, nullptr, &mockTriggerHandler, &mockSampleRateReader, &mockEventListener, nullptr);
    vector<ValidationError> validationErrors;
    json json = R"({
            "type": "not-things_timeseq_script",
            "version": ")" SCRIPT_VERSION_1_4_0 R"(",
            "timelines": [
                {
                    "lanes": [
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-1" }
                            ]
                        }
                    ]
                }
            ],
            "component-pool": {
                "segments" : [
                    {
                        "id": "segment-1",
                        "duration": { "trigger": "my-duration-trigger" },
                        "actions": [
                            {
                                "timing": "gate",
                                "output": 1
                            }
                        ]
                    }
                ]
            }
        })"_json;

    pair<shared_ptr<Script>, shared_ptr<Processor>> script = loadProcessor(processorLoader, json, validationErrors);
	EXPECT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Action_GateActionWithTriggerDurationWithoutDivision, "/component-pool/segments/0/actions/0");
}

TEST(TimeSeqProcessorDuration, DurationWithTriggerAndNoDivisionShouldAdvanceOnEachTriggerForLoopingSingleSegment) {
    testing::NiceMock<MockEventListener> mockEventListener;
    testing::NiceMock<MockTriggerHandler> mockTriggerHandler;
    testing::NiceMock<MockSampleRateReader> mockSampleRateReader;
    ProcessorLoader processorLoader(nullptr, nullptr, &mockTriggerHandler, &mockSampleRateReader, &mockEventListener, nullptr);
    vector<ValidationError> validationErrors;
    json json = R"({
            "type": "not-things_timeseq_script",
            "version": ")" SCRIPT_VERSION_1_4_0 R"(",
            "timelines": [
                {
                    "lanes": [
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-1" }
                            ]
                        }
                    ]
                }
            ],
            "component-pool": {
                "segments" : [
                    {
                        "id": "segment-1",
                        "duration": { "trigger": "my-duration-trigger" },
                        "actions": [
                            {
                                "timing": "start",
                                "trigger": "trigger-1.start"
                            },
                            {
                                "timing": "end",
                                "trigger": "trigger-1.end"
                            }
                        ]
                    }
                ]
            }
        })"_json;

    pair<shared_ptr<Script>, shared_ptr<Processor>> script = loadProcessor(processorLoader, json, validationErrors);
    EXPECT_NO_ERRORS(validationErrors);
    ASSERT_EQ(script.second->m_timelines.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes[0]->m_segments.size(), 1u);

    vector<string> emptyTriggers = {};
    vector<string> durationTrigger = { "my-duration-trigger" };
    {
        testing::InSequence inSequence;

        // First iteration
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(20).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 10x a getTrigger for the lane and a getTrigger for the duration
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
        EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);

        // Second iteration
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(40).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 10x a getTrigger for the lane and a getTrigger for the duration
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
        EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);

        // Third iteration
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(60).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 10x a getTrigger for the lane and a getTrigger for the duration
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
        EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);
    }

    for (int i = 0; i < 1 + 10 + 2 + 20 + 2 + 30 + 1; i++) {
        script.second->process();
    }
}

TEST(TimeSeqProcessorDuration, DurationWithTriggerAndDivisionShouldAdvanceOnEachTriggerForLoopingMultipleSegments) {
    testing::NiceMock<MockEventListener> mockEventListener;
    testing::NiceMock<MockTriggerHandler> mockTriggerHandler;
    testing::NiceMock<MockSampleRateReader> mockSampleRateReader;
    ProcessorLoader processorLoader(nullptr, nullptr, &mockTriggerHandler, &mockSampleRateReader, &mockEventListener, nullptr);
    vector<ValidationError> validationErrors;
    json json = R"({
            "type": "not-things_timeseq_script",
            "version": ")" SCRIPT_VERSION_1_4_0 R"(",
            "timelines": [
                {
                    "lanes": [
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-1" },
                                { "ref": "segment-2" },
                                { "ref": "segment-3" },
                                { "ref": "segment-4" }
                            ]
                        }
                    ]
                }
            ],
            "component-pool": {
                "segments" : [
                    {
                        "id": "segment-1",
                        "duration": { "trigger": "my-duration-trigger" },
                        "actions": [
                            {
                                "timing": "start",
                                "trigger": "trigger-1.start"
                            },
                            {
                                "timing": "end",
                                "trigger": "trigger-1.end"
                            }
                        ]
                    },
                    {
                        "id": "segment-2",
                        "duration": { "trigger": "my-duration-trigger", "division": 2 },
                        "actions": [
                            {
                                "timing": "start",
                                "trigger": "trigger-2.start"
                            },
                            {
                                "timing": "end",
                                "trigger": "trigger-2.end"
                            }
                        ]
                    },
                    {
                        "id": "segment-3",
                        "duration": { "trigger": "my-duration-trigger", "division": 4 },
                        "actions": [
                            {
                                "timing": "start",
                                "trigger": "trigger-3.start"
                            },
                            {
                                "timing": "end",
                                "trigger": "trigger-3.end"
                            }
                        ]
                    },
                    {
                        "id": "segment-4",
                        "duration": { "trigger": "my-duration-trigger", "division": 3 },
                        "actions": [
                            {
                                "timing": "start",
                                "trigger": "trigger-4.start"
                            },
                            {
                                "timing": "end",
                                "trigger": "trigger-4.end"
                            }
                        ]
                    }
                ]
            }
        })"_json;

    pair<shared_ptr<Script>, shared_ptr<Processor>> script = loadProcessor(processorLoader, json, validationErrors);
    EXPECT_NO_ERRORS(validationErrors);
    ASSERT_EQ(script.second->m_timelines.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes[0]->m_segments.size(), 4u);

    vector<string> emptyTriggers = {};
    vector<string> durationTrigger = { "my-duration-trigger" };
    {
        testing::InSequence inSequence;

        for (int i = 0; i < 5; i++) {
            // First segment (1 division)
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 1x a getTrigger for the lane and a getTrigger for the duration
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);

            // Second segment (2 divisions)
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-2.start")).Times(1);
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
            for (int j = 0; j < 2; j++) {
                EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2 * (j + 1)).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 2x a getTrigger for the lane and a getTrigger for the duration, once for the first iteration, twice for the second
                EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
            }
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-2.end")).Times(1);

            // Third segment (4 divisions)
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-3.start")).Times(1);
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
            for (int j = 0; j < 4; j++) {
                EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2 * (j + 1)).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 2x a getTrigger for the lane and a getTrigger for the duration, once for the first iteration, twice for the second, etc.
                EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
            }
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-3.end")).Times(1);

            // Fourth segment (3 divisions)
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-4.start")).Times(1);
            EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
            for (int j = 0; j < 3; j++) {
                EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 2x a getTrigger for the lane and a getTrigger for the duration
                EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
            }
            EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-4.end")).Times(1);
        }
    }

    for (int i = 0; i < (3 + 6 + 15 + 7) * 5; i++) {
        script.second->process();
    }
}

TEST(TimeSeqProcessorDuration, DurationWithTriggerAndNoDivisionShouldHandleGlideActions) {
    testing::NiceMock<MockEventListener> mockEventListener;
    testing::NiceMock<MockTriggerHandler> mockTriggerHandler;
    testing::NiceMock<MockSampleRateReader> mockSampleRateReader;
    testing::NiceMock<MockPortHandler> mockPortHandler;
    ProcessorLoader processorLoader(&mockPortHandler, nullptr, &mockTriggerHandler, &mockSampleRateReader, &mockEventListener, nullptr);
    vector<ValidationError> validationErrors;
    json json = R"({
            "type": "not-things_timeseq_script",
            "version": ")" SCRIPT_VERSION_1_4_0 R"(",
            "timelines": [
                {
                    "lanes": [
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-1" }
                            ]
                        },
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-2" },
                                { "ref": "segment-3" }
                            ]
                        }
                    ]
                }
            ],
            "component-pool": {
                "segments" : [
                    {
                        "id": "segment-1",
                        "duration": { "trigger": "trigger1" },
                        "actions": [
                            {
                                "timing": "glide",
                                "start-value": 0,
                                "end-value": 10,
                                "output": 1
                            }
                        ]
                    },
                    {
                        "id": "segment-2",
                        "duration": { "trigger": "trigger2" },
                        "actions": [
                            {
                                "timing": "glide",
                                "start-value": 1,
                                "end-value": 5,
                                "output": 2
                            }
                        ]
                    },
                    {
                        "id": "segment-3",
                        "duration": { "trigger": "trigger2", "division": 1 },
                        "actions": [
                            {
                                "timing": "glide",
                                "start-value": 9,
                                "end-value": 6,
                                "output": 2
                            }
                        ]
                    }
                ]
            }
        })"_json;

    pair<shared_ptr<Script>, shared_ptr<Processor>> script = loadProcessor(processorLoader, json, validationErrors);
    EXPECT_NO_ERRORS(validationErrors);
    ASSERT_EQ(script.second->m_timelines.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes.size(), 2u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes[0]->m_segments.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes[1]->m_segments.size(), 2u);

    vector<string> emptyTriggers = {};
    vector<string> durationTrigger1 = { "trigger1" };
    vector<string> durationTrigger2 = { "trigger2" };
    {
        testing::InSequence inSequence;

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Both lanes should start their first segment on the start value
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // Don't let the segment in the first lane complete yet
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1);
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2)); // Let the segment in the second lane complete
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 5.f)).Times(1); // The first segment of the second lane immediately completed, so it should immediately jump to the end of the glide

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Let the first lane complete a segment, and the second lane waits
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 10.f)).Times(1); // The segment of the first lane should move to the end glide value now
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 9.f)).Times(1); // The second segment of the second lane should now go to the start value

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Let both lanes complete a segment
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 10.f)).Times(1); // The segment of the first lane should immediately go to the end glide value again
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 6.f)).Times(1); // The second segment of the second lane should now go to its end value

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Let both lanes wait
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1); // The segment of the first lane should stay on the start glide value
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 1.f)).Times(1); // The first segment of the second lane should now go to its start value

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Let both lanes wait again
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1); // Glide actions always perform their action, so even though the duration is waiting, the action will still perform an update
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 1.f)).Times(1); // Glide actions always perform their action, so even though the duration is waiting, the action will still perform an update

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Only advance the second lane
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1); // Glide actions always perform their action, so even though the duration is waiting, the action will still perform an update
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 5.f)).Times(1); // The first segment of the second lane should now go to its end value
    }

    for (int i = 0; i < 6; i++) {
        script.second->process();
    }
}

// TEST(TimeSeqProcessorDuration, DurationWithTriggerAndDivisionShouldHandleGlideAndGateActions) {
//     testing::NiceMock<MockEventListener> mockEventListener;
//     testing::NiceMock<MockTriggerHandler> mockTriggerHandler;
//     testing::NiceMock<MockSampleRateReader> mockSampleRateReader;
//     ProcessorLoader processorLoader(nullptr, nullptr, &mockTriggerHandler, &mockSampleRateReader, &mockEventListener, nullptr);
//     vector<ValidationError> validationErrors;
//     json json = R"({
//             "type": "not-things_timeseq_script",
//             "version": ")" SCRIPT_VERSION_1_4_0 R"(",
//             "timelines": [
//                 {
//                     "lanes": [
//                         {
//                             "loop": true,
//                             "segments": [
//                                 { "ref": "segment-1" }
//                             ]
//                         }
//                     ]
//                 }
//             ],
//             "component-pool": {
//                 "segments" : [
//                     {
//                         "id": "segment-1",
//                         "duration": { "trigger": "my-duration-trigger", "division": 10 },
//                         "actions": [
//                             {
//                                 "timing": "glide",
//                                 "start-value": 0,
//                                 "end-value": 10
//                             },
//                             {
//                                 "timing": "gate",
//                                 "gate
//                             }
//                         ]
//                     }
//                 ]
//             }
//         })"_json;

//     pair<shared_ptr<Script>, shared_ptr<Processor>> script = loadProcessor(processorLoader, json, validationErrors);
//     EXPECT_NO_ERRORS(validationErrors);
//     ASSERT_EQ(script.second->m_timelines.size(), 1u);
//     EXPECT_EQ(script.second->m_timelines[0]->m_lanes.size(), 1u);
//     EXPECT_EQ(script.second->m_timelines[0]->m_lanes[0]->m_segments.size(), 1u);

//     vector<string> emptyTriggers = {};
//     vector<string> durationTrigger = { "my-duration-trigger" };
//     {
//         testing::InSequence inSequence;

//         // First iteration
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
//         EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(20).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 10x a getTrigger for the lane and a getTrigger for the duration
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
//         EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);

//         // Second iteration
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
//         EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(40).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 10x a getTrigger for the lane and a getTrigger for the duration
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
//         EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);

//         // Third iteration
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
//         EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.start")).Times(1);
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the duration trigger detection
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(60).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // 10x a getTrigger for the lane and a getTrigger for the duration
//         EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger)); // the duration trigger will fire (the lane doesn't react to the duration trigger)
//         EXPECT_CALL(mockTriggerHandler, setTrigger("trigger-1.end")).Times(1);
//     }

//     for (int i = 0; i < 1 + 10 + 2 + 20 + 2 + 30 + 1; i++) {
//         script.second->process();
//     }
// }