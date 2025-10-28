#include <stdio.h>
#include <string.h>

#include "Queue.h"
/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketCreate(QUEUE8_t *pQ8, uint8_t *pBuf, uint32_t bufSize)
{
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pBuf);
    ASSERT_PARAM(bufSize);

    pQ8->bufSize    = bufSize;
    pQ8->pBuf       = pBuf;
    pQ8->pStart     = pBuf;
    pQ8->pEnd       = pBuf;

    return (0);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketIn(QUEUE8_t *pQ8, uint8_t *pData, uint32_t len)
{
    volatile uint8_t    *pEnd    = NULL;
    volatile uint32_t    index   = 0;

    ASSERT_PARAM(pData);
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pBuf);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pEnd = pQ8->pEnd;

    for (index = 0; index < len; index++)
    {
        if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
        {
            pEnd = pQ8->pBuf;
        }

        if (pEnd == pQ8->pStart)
        {
            break;
        }

        *pQ8->pEnd = *pData++;

        pQ8->pEnd = pEnd;
    }

    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketOut(QUEUE8_t *pQ8, uint8_t *pData, uint32_t dataLen)
{
    volatile uint8_t    *pStart   = NULL;
    volatile uint32_t index = 0;

    ASSERT_PARAM(pData);
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pBuf);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pStart = pQ8->pStart;

    while ((pStart != pQ8->pEnd) && (index < dataLen) && (index < pQ8->bufSize))
    {
        pData[index++] = *pStart++;

        if (pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    pQ8->pStart = pStart;

    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketLengthGet(QUEUE8_t *pQ8)
{
    volatile uint8_t    *pStart     = NULL;
    uint32_t            index       = 0;

    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pStart = pQ8->pStart;

    while ((pStart != pQ8->pEnd) && (index < pQ8->bufSize))
    {
        index++;

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketStartEndDifferentCharSplit(QUEUE8_t *pQ8, uint8_t startChar, uint8_t endChar, uint8_t *pData, uint32_t dataLen)
{
    int32_t count;
    int32_t index;
    volatile uint8_t *pStart;
    volatile uint8_t *pEnd;

    ASSERT_PARAM(pData);
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pBuf);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pStart      = pQ8->pStart;
    count       = pQ8->bufSize;

    while ((pStart != pQ8->pEnd) && count--)
    {
        if (startChar == *pStart)
        {
            break;
        }

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    if (pStart == pQ8->pEnd)
    {
        return (0);
    }

    if (count == -1)
    {
        return (0);
    }

    pEnd = pStart;

    if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
    {
        pEnd = pQ8->pBuf;
    }

    while ((pEnd != pQ8->pEnd) && count--)
    {
        if (endChar == *pEnd)
        {
            break;
        }

        if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
        {
            pEnd = pQ8->pBuf;
        }
    }

    if (pEnd == pQ8->pEnd)
    {
        return (0);
    }

    if (count == -1)
    {
        return (0);
    }

    if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
    {
        pEnd = pQ8->pBuf;
    }

    count   = pQ8->bufSize - count;
    index   = 0;

    while ((pStart != pEnd) && (index < dataLen) && (index < pQ8->bufSize) && count--)
    {
        pData[index++] = *pStart++;

        if (pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    pQ8->pStart = pEnd;
    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketStartEndCharSplit(QUEUE8_t *pQ8, uint8_t splitChar, uint8_t *pData, uint32_t dataLen)
{
    int32_t count;
    int32_t index;
    volatile uint8_t *pStart;
    volatile uint8_t *pEnd;

    ASSERT_PARAM(pData);
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pBuf);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pStart      = pQ8->pStart;
    count       = pQ8->bufSize;

    while ((pStart != pQ8->pEnd) && count--)
    {
        if (splitChar == *pStart)
        {
            break;
        }

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    if (pStart == pQ8->pEnd)
    {
        return (0);
    }

    if (count == -1)
    {
        return (0);
    }

    pEnd = pStart;

    if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
    {
        pEnd = pQ8->pBuf;
    }

    while ((pEnd != pQ8->pEnd) && count--)
    {
        if (splitChar == *pEnd)
        {
            break;
        }

        if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
        {
            pEnd = pQ8->pBuf;
        }
    }

    if (pEnd == pQ8->pEnd)
    {
        return (0);
    }

    if (count == -1)
    {
        return (0);
    }

    if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
    {
        pEnd = pQ8->pBuf;
    }

    count   = pQ8->bufSize - count;
    index   = 0;

    while ((pStart != pEnd) && (index < dataLen) && (index < pQ8->bufSize) && count--)
    {
        pData[index++] = *pStart++;

        if (pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    if (index <= 2)
    {
        index = 0;

        if (--pStart < pQ8->pBuf)
        {
            pStart = pQ8->pBuf + pQ8->bufSize - 1;
        }
    }

    pQ8->pStart = pStart;
    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketCharSplit(QUEUE8_t *pQ8, uint8_t splitChar, uint8_t *pData, uint32_t dataLen)
{
    int32_t count;
    int32_t index;
    volatile uint8_t *pStart;
    volatile uint8_t *pEnd;

    ASSERT_PARAM(pData);
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pBuf);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pStart      = pQ8->pStart;
    count       = pQ8->bufSize;

    while ((pStart != pQ8->pEnd) && count--)
    {
        if (splitChar == *pStart)
        {
            break;
        }

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    if (pStart == pQ8->pEnd)
    {
        return (0);
    }

    if (count == -1)
    {
        return (0);
    }

    pEnd = pStart;

    if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
    {
        pEnd = pQ8->pBuf;
    }

    pStart      = pQ8->pStart;
    count       = pQ8->bufSize;
    index       = 0;

    while ((pStart != pEnd) && (index < dataLen) && count--)
    {
        pData[index++] = *pStart;

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    pQ8->pStart = pStart;
    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_PacketDoubleEndCharSplit(QUEUE8_t *pQ8, uint8_t splitChar1, uint8_t splitChar2, uint8_t *pData, uint32_t dataLen)
{
    int32_t count;
    int32_t index;
    volatile uint8_t *pStart;
    volatile uint8_t *pEnd;
    uint8_t lastChar = 0;

    ASSERT_PARAM(pData);
    ASSERT_PARAM(pQ8);
    ASSERT_PARAM(pQ8->pBuf);
    ASSERT_PARAM(pQ8->pStart);
    ASSERT_PARAM(pQ8->pEnd);

    pStart      = pQ8->pStart;
    count       = pQ8->bufSize;

    while ((pStart != pQ8->pEnd) && count--)
    {
        if ((splitChar1 == lastChar) && (splitChar2 == *pStart))
        {
            break;
        }

        lastChar = *pStart;

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    if (pStart == pQ8->pEnd)
    {
        return (0);
    }

    if (count == -1)
    {
        return (0);
    }

    pEnd = pStart;

    if (++pEnd >= pQ8->pBuf + pQ8->bufSize)
    {
        pEnd = pQ8->pBuf;
    }

    pStart      = pQ8->pStart;
    count       = pQ8->bufSize;
    index       = 0;

    while ((pStart != pEnd) && (index < dataLen) && count--)
    {
        pData[index++] = *pStart;

        if (++pStart >= pQ8->pBuf + pQ8->bufSize)
        {
            pStart = pQ8->pBuf;
        }
    }

    pQ8->pStart = pStart;
    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_StructCreate(QUEUE_STRUCT_t *pQueue, void *pBuf, uint32_t bufSize, uint16_t blkSize)
{
    ASSERT_PARAM(pQueue);
    ASSERT_PARAM(pBuf);
    ASSERT_PARAM(bufSize);
    ASSERT_PARAM(blkSize);

    pQueue->elemSize    = blkSize;
    pQueue->sumCount    = bufSize / blkSize;
    pQueue->pBuf        = pBuf;
    pQueue->start       = 0;
    pQueue->end         = 0;
    return (0);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_StructIn(QUEUE_STRUCT_t *pQueue, void *pData, uint32_t blkCount)
{
    uint32_t i   = blkCount;
    uint32_t end = 0;

    ASSERT_PARAM(pQueue);
    ASSERT_PARAM(pQueue->pBuf);
    ASSERT_PARAM(pData);

    end = pQueue->end;

    for (i = 0; i < blkCount; i++)
    {
        if (++end >= pQueue->sumCount)
        {
            end = 0;
        }

        if (end == pQueue->start)
        {
            break;
        }

        memcpy((uint8_t *)pQueue->pBuf + pQueue->end * pQueue->elemSize, pData, pQueue->elemSize);

        pData = (uint8_t *)pData + pQueue->elemSize;
        pQueue->end = end;
    }

    return (i);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_StructOut(QUEUE_STRUCT_t *pQueue, void *pData, uint32_t blkCount)
{
    uint32_t index = 0;

    ASSERT_PARAM(pQueue);
    ASSERT_PARAM(pQueue->pBuf);
    ASSERT_PARAM(pData);

    while ((pQueue->start != pQueue->end) && (index < pQueue->sumCount) && (index < blkCount))
    {
        memcpy(pData, (uint8_t *)pQueue->pBuf + pQueue->start * pQueue->elemSize, pQueue->elemSize);

        pData = (uint8_t *)pData + pQueue->elemSize;
        index++;

        if (++pQueue->start >= pQueue->sumCount)
        {
            pQueue->start = 0;
        }
    }

    return (index);
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
uint32_t QUEUE_StructCountGet(QUEUE_STRUCT_t *pQueue)
{
    uint32_t index = 0;
    uint32_t start = 0;

    ASSERT_PARAM(pQueue);
    ASSERT_PARAM(pQueue->pBuf);

    start = pQueue->start;

    while ((start != pQueue->end) && (index < pQueue->sumCount))
    {
        index++;

        if (++start >= pQueue->sumCount)
        {
            start = 0;
        }
    }

    return (index);
}

#if     DEBUG_FULL_ASSERT

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void ASSERT_FAILED(uint8_t *file, uint32_t line)
{
    uint8_t flg = 1;

    printf("wrong information file:%s number %d line\r\n", file, line);

    while (flg)
    {
    }
}

#endif

