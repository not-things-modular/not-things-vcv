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
	vector<string> durationTriggerBoth = { "trigger1", "trigger2" };
    {
        testing::InSequence inSequence;

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
        // Both lanes should start their first segment on the start value
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(emptyTriggers)); // Don't let the segment in the first lane complete yet
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1);
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2)); // Let the segment in the second lane complete
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 5.f)).Times(1); // The first segment of the second lane immediately completed, so it should immediately jump to the end of the glide

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1)); // The first getTrigger for the lane start/stop detection
        // Let the first lane complete a segment, and the second lane waits
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 10.f)).Times(1); // The segment of the first lane should move to the end glide value now
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 9.f)).Times(1); // The second segment of the second lane should now go to the start value

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTriggerBoth)); // The first getTrigger for the lane start/stop detection
        // Let both lanes complete a segment
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTriggerBoth));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 10.f)).Times(1); // The segment of the first lane should immediately go to the end glide value again
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTriggerBoth));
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

        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2)); // The first getTrigger for the lane start/stop detection
        // Only advance the second lane
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1); // Glide actions always perform their action, so even though the duration is waiting, the action will still perform an update
        EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger2));
        EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 5.f)).Times(1); // The first segment of the second lane should now go to its end value
    }

    for (int i = 0; i < 6; i++) {
        script.second->process();
    }
}

TEST(TimeSeqProcessorDuration, DurationWithTriggerAndDivisionShouldHandleGlideActions) {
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
                                { "ref": "segment-1" },
                                { "ref": "segment-2" }
                            ]
                        }
                    ]
                }
            ],
            "component-pool": {
                "segments" : [
                    {
                        "id": "segment-1",
                        "duration": { "trigger": "trigger1", "division": 5 },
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
                        "duration": { "trigger": "trigger1", "division": 4 },
                        "actions": [
                            {
                                "timing": "glide",
                                "start-value": 3,
                                "end-value": 9,
                                "output": 1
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
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes[0]->m_segments.size(), 2u);

    vector<string> emptyTriggers = {};
    vector<string> durationTrigger1 = { "trigger1" };
    {
        testing::InSequence inSequence;

		for (int l = 0; l < 2; l++) {
			// Don't let the lane start yet
			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // Don't let the segment in the first lane complete yet
			EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1); // The first segment should be on the start value

			// Advance the lane
			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger1)); // The first getTrigger for the lane start/stop detection
			EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 2.f)).Times(1); // The segment should move to 1/5th of the end value

			// Wait for one step
			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
			EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 2.f)).Times(1); // The segment should move to 1/5th of the end value

			// Advance the first segment until the end
			for (int i = 0; i < 4; i++) {
				EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger1)); // The first getTrigger for the lane start/stop detection
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 4.f + (i * 2.f))).Times(1); // The segment should move all the way to the end value
			}

			// Don't let the next segment advance yet
			for (int i = 0; i < 2; i++) {
				EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(emptyTriggers)); // The first getTrigger for the lane start/stop detection
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 3.f)).Times(1);
			}

			// Let the second segment complete
			for (int i = 0; i < 4; i++) {
				EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(2).WillRepeatedly(testing::ReturnRef(durationTrigger1)); // The first getTrigger for the lane start/stop detection
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 4.5f + (i * 1.5f))).Times(1);
			}
		}
	}

    for (int i = 0; i < 13 * 2; i++) {
        script.second->process();
    }
}

TEST(TimeSeqProcessorDuration, DurationWithTriggerAndDivisionShouldHandleGateActions) {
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
                                { "ref": "segment-1" },
                                { "ref": "segment-2" }
                            ]
                        },
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-3" }
                            ]
                        },
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-4" },
                                { "ref": "segment-5" }
                            ]
                        },
                        {
                            "loop": true,
                            "segments": [
                                { "ref": "segment-6" }
                            ]
                        }
                    ]
                }
            ],
            "component-pool": {
                "segments" : [
                    {
                        "id": "segment-1",
                        "duration": { "trigger": "trigger1", "division": 2 },
                        "actions": [
                            {
                                "timing": "gate",
                                "output": 1
                            }
                        ]
                    },
                    {
                        "id": "segment-2",
                        "duration": { "trigger": "trigger1", "division": 3 },
                        "actions": [
                            {
                                "timing": "gate",
                                "output": 1
                            }
                        ]
                    },
                    {
                        "id": "segment-3",
                        "duration": { "trigger": "trigger1", "division": 4 },
                        "actions": [
                            {
                                "timing": "gate",
                                "output": 2
                            }
                        ]
                    },
                    {
                        "id": "segment-4",
                        "duration": { "trigger": "trigger1", "division": 5 },
                        "actions": [
                            {
                                "timing": "gate",
								"gate-high-ratio": 0.8,
                                "output": 3
                            }
                        ]
                    },
                    {
                        "id": "segment-5",
                        "duration": { "trigger": "trigger1", "division": 5 },
                        "actions": [
                            {
                                "timing": "gate",
								"gate-high-ratio": 0.2,
                                "output": 3
                            }
                        ]
                    },
                    {
                        "id": "segment-6",
                        "duration": { "trigger": "trigger1", "division": 13 },
                        "actions": [
                            {
                                "timing": "gate",
                                "output": 4
                            }
                        ]
                    }
                ]
            }
        })"_json;

    pair<shared_ptr<Script>, shared_ptr<Processor>> script = loadProcessor(processorLoader, json, validationErrors);
    EXPECT_NO_ERRORS(validationErrors);
    ASSERT_EQ(script.second->m_timelines.size(), 1u);
    EXPECT_EQ(script.second->m_timelines[0]->m_lanes.size(), 4u);

	int counter = 0;
    vector<string> emptyTriggers = {};
    vector<string> durationTrigger1 = { "trigger1" };
    {
        testing::InSequence inSequence;

		for (int i = 0; i < 100; i++) {
			// Allow all lanes to advance a step
			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1)); // Don't let the segment in the first lane complete yet
			
			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1)); // Don't let the segment in the first lane complete yet
			if (i % 5 == 0) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 10.f)).Times(1);
			}
			// The first lane goes low on the first of 5 ticks due to the 2-division halfway point
			if (i % 5 == 1) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1);
			}
			// And back high on the second tick due to the same segment ending
			else if (i % 5 == 2) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 10.f)).Times(1);
			}
			// Low again on the 3 tick due to the third segment going past its halfway point (in between tick 3 and 4)
			else if (i % 5 == 3) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(0, 0, 0.f)).Times(1);
			}

			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1)); // Don't let the segment in the first lane complete yet
			if (i % 4 == 0) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 10.f)).Times(1);
			}
			// The second lane goes low on the second of 4 ticks
			if (i % 4 == 2) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(1, 0, 0.f)).Times(1);
			}

			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1)); // Don't let the segment in the first lane complete yet
			if (i % 10 == 0) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(2, 0, 10.f)).Times(1);
			}
			// The third lane goes low on the fourth of 10 ticks (5 ticks segment with gate-high-ratio of 0.8 = 4th tick)
			else if (i % 10 == 4) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(2, 0, 0.f)).Times(1);
			}
			// Back high on the fifth of 10 ticks to start the second segment
			else if (i % 10 == 5) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(2, 0, 10.f)).Times(1);
			}
			// And low again on the sixth tick due to the gate-high-ration of 0.2 on the second segment
			else if (i % 10 == 6) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(2, 0, 0.f)).Times(1);
			}

			EXPECT_CALL(mockTriggerHandler, getTriggers()).Times(1).WillOnce(testing::ReturnRef(durationTrigger1)); // Don't let the segment in the first lane complete yet
			if (i % 13 == 0) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(3, 0, 10.f)).Times(1);
			}
			// The fourth lane goes reaches the mid point at 6 ticks out of 13
			else if (i % 13 == 6) {
				EXPECT_CALL(mockPortHandler, setOutputPortVoltage(3, 0, 0.f)).Times(1);
			}

			counter++;
		}
	}

    for (int i = 0; i < counter; i++) {
        script.second->process();
    }
}
