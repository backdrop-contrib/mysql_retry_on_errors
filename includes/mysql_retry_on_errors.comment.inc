<?php

/**
 * Saves comments, and retries if there is a temporary database error.
 */
class MysqlRetryOnErrorsCommentStorageController extends CommentStorageController {
  use MysqlRetryOnErrorsSaveTrait;
}
