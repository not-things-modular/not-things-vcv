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